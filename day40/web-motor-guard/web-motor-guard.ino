/*
  web-motor-guard  (Day 40, M2)

  What it does:
    Phone web page controls a motor (LED on GPIO32 for now) over WiFi.
    - Boots DISARMED: the motor stays at 0 until you press ARM.
    - Slider (0..100 %) sets the target when released; the motor ramps toward it
      (up 1 % / 10 ms, down 3 % / 10 ms) so it never jumps.
    - STOP = disarm + motor 0 immediately (kill switch, no ramp).
    - WiFi lost = disarm (stays disarmed when WiFi comes back).
    - Battery guard (Day 39, pot on GPIO35 as a fake LiPo):
        LOW      -> motor limited to 50 %
        CRITICAL -> disarm + motor 0, ARM refused until reset (latched)

  Priority in applyMotor() (weak -> strong, last line wins):
    4. slider target  3. LOW cap 50 %  2. disarmed -> 0  1. CRITICAL -> disarm

  Rules:
    - Handlers only STORE what the user wants (targetPercent / isArmed).
    - applyMotor() is the ONLY place that writes the motor pin.
    - armMotor() / disarmMotor() are the ONLY writers of isArmed.

  Pages: /  /motor/speed?percent=N  /motor/arm  /motor/stop  /status (live numbers)
  Open http://<board IP>/ or http://duy-motor.local on the same WiFi.
*/

#include <DuyWifi.h>
#include <WiFi.h>
#include <secrets.h>
#include "WebServer.h"
#include <ESPmDNS.h>

// ===== 0. Web + motor =====
WebServer server(80);
WifiState lastState = WIFI_CONNECTING;

const int MOTOR_PIN = 32;
const int LOW_LIMIT_PERCENT = 50;       // max motor % while battery is LOW
const int RAMP_UP_STEP = 1;             // % per ramp step going up
const int RAMP_DOWN_STEP = 3;           // % per ramp step going down
const unsigned long RAMP_INTERVAL_MS = 10;

bool isArmed = false;                   // written only by armMotor / disarmMotor
int targetPercent = 0;                  // what the user asked for (handlers write)
int motorPercent = 0;                   // what the motor runs at now (applyMotor writes)
unsigned long lastRampMs = 0;

// ===== 1. Pins (battery guard) =====
const int VIN_SENSE_PIN = 35;
const int GREEN_LED_PIN = 17;
const int YELLOW_LED_PIN = 16;
const int RED_LED_PIN = 18;
const int BUZZER_PIN = 19;

const int ledPins[] = { GREEN_LED_PIN, YELLOW_LED_PIN, RED_LED_PIN };
const int ledCount = sizeof(ledPins) / sizeof(ledPins[0]);

// ===== 2. Thresholds (mV) =====
const int LOW_ENTER_MV = 3500;       // below this for HOLD_MS -> LOW
const int LOW_EXIT_MV = 3600;        // above this for HOLD_MS -> back to OK
const int CRITICAL_ENTER_MV = 3300;  // below this for HOLD_MS -> CRITICAL (latched)

// ===== 3. Timing (ms) =====
const unsigned long HOLD_MS = 2000;
const unsigned long BATTERY_READ_INTERVAL_MS = 100;
const unsigned long PRINT_BATTERY_INTERVAL_MS = 1000;
const unsigned long YELLOW_BLINK_INTERVAL_MS = 500;  // toggle every 500 ms = 1 Hz
const unsigned long LOW_HORN_INTERVAL_MS = 5000;
const unsigned long CRITICAL_HORN_INTERVAL_MS = 1000;
const unsigned long LOW_BEEP_MS = 100;
const unsigned long CRITICAL_BEEP_MS = 200;

// ===== 4. Buzzer / ADC =====
const int BUZZER_FREQ_HZ = 2000;
const int AVERAGE_SAMPLES = 16;
const int DIVIDER_RATIO = 2;

// ===== 5. Battery curve (mV -> %) =====
struct BatteryPoint {
  int mv;
  int percentBat;
};

const BatteryPoint batteryCurve[] = {
  { 3300, 0 },
  { 3600, 5 },
  { 3700, 15 },
  { 3750, 25 },
  { 3800, 40 },
  { 3850, 55 },
  { 3950, 70 },
  { 4050, 85 },
  { 4200, 100 },
};
const int pointCount = sizeof(batteryCurve) / sizeof(batteryCurve[0]);

// ===== 6. Battery state =====
enum BatteryState { STATE_OK, STATE_LOW, STATE_CRITICAL };
BatteryState state = STATE_OK;

// hold-time pairs (was = last pass, since = when it started)
bool wasBelowCritical = false;
unsigned long belowCriticalSinceMs = 0;
bool wasBelowLow = false;
unsigned long belowLowSinceMs = 0;
bool wasAboveExit = false;
unsigned long aboveExitSinceMs = 0;

// ===== 7. Output timers =====
bool isYellowOn = false;
unsigned long lastBlinkMs = 0;
unsigned long lastHornMs = 0;

// ===== 8. Reading + print timers =====
int batteryMv = 0;
unsigned long lastReadMs = 0;
unsigned long lastPrintMs = 0;


// ---------- Battery functions (Day 39) ----------

const char* stateText(BatteryState currentState) {
  switch (currentState) {
    case STATE_OK: return "OK";
    case STATE_LOW: return "LOW";
    case STATE_CRITICAL: return "CRITICAL";
    default: return "?";
  }
}

int readOnceMv() {
  return analogReadMilliVolts(VIN_SENSE_PIN);
}

int readBatteryMv() {
  uint32_t sum = 0;
  for (int i = 0; i < AVERAGE_SAMPLES; i++) {
    sum += readOnceMv();
  }
  return (sum / AVERAGE_SAMPLES) * DIVIDER_RATIO;
}

int percentFromMv(const BatteryPoint* curve, int mv) {
  mv = constrain(mv, curve[0].mv, curve[pointCount - 1].mv);
  for (int i = 0; i < pointCount - 1; i++) {
    BatteryPoint low = curve[i];
    BatteryPoint high = curve[i + 1];
    if (mv <= high.mv) {
      return low.percentBat + (mv - low.mv) * (high.percentBat - low.percentBat) / (high.mv - low.mv);
    }
  }
  return 100;
}

void printBattery(int mv, int percent) {
  Serial.printf("[bat] %.3f V  %d %%\n", mv / 1000.0, percent);
}

void updateBatteryState(int mv, unsigned long now) {
  if (state == STATE_CRITICAL) return;  // latched

  // any -> CRITICAL
  bool isBelowCritical = mv < CRITICAL_ENTER_MV;
  if (isBelowCritical && !wasBelowCritical) {
    belowCriticalSinceMs = now;
  }
  if (isBelowCritical && now - belowCriticalSinceMs >= HOLD_MS) {
    state = STATE_CRITICAL;
    lastHornMs = now;
    return;
  }
  wasBelowCritical = isBelowCritical;

  // OK -> LOW
  bool isBelowLow = mv < LOW_ENTER_MV;
  if (isBelowLow && !wasBelowLow) {
    belowLowSinceMs = now;
  }
  if (state == STATE_OK && isBelowLow && now - belowLowSinceMs >= HOLD_MS) {
    state = STATE_LOW;
    lastBlinkMs = now;
    lastHornMs = now;
  }
  wasBelowLow = isBelowLow;

  // LOW -> OK
  bool isAboveExit = mv >= LOW_EXIT_MV;
  if (isAboveExit && !wasAboveExit) {
    aboveExitSinceMs = now;
  }
  if (isAboveExit && now - aboveExitSinceMs >= HOLD_MS) {
    state = STATE_OK;
  }
  wasAboveExit = isAboveExit;
}

void showLeds() {
  digitalWrite(GREEN_LED_PIN, state == STATE_OK ? HIGH : LOW);
  digitalWrite(RED_LED_PIN, state == STATE_CRITICAL ? HIGH : LOW);
  if (state != STATE_LOW) digitalWrite(YELLOW_LED_PIN, LOW);
}

// LEDs + buzzer only. The motor is handled by applyMotor().
void runStateOutputs(unsigned long now) {
  switch (state) {
    case STATE_OK:
      break;

    case STATE_LOW:
      if (now - lastBlinkMs >= YELLOW_BLINK_INTERVAL_MS) {
        lastBlinkMs = now;
        isYellowOn = !isYellowOn;
        digitalWrite(YELLOW_LED_PIN, isYellowOn);
      }
      if (now - lastHornMs >= LOW_HORN_INTERVAL_MS) {
        lastHornMs = now;
        tone(BUZZER_PIN, BUZZER_FREQ_HZ, LOW_BEEP_MS);
      }
      break;

    case STATE_CRITICAL:
      if (now - lastHornMs >= CRITICAL_HORN_INTERVAL_MS) {
        lastHornMs = now;
        tone(BUZZER_PIN, BUZZER_FREQ_HZ, CRITICAL_BEEP_MS);
      }
      break;
  }
}


// ---------- Motor functions ----------

// only writers of isArmed
void armMotor() {
  isArmed = true;
  targetPercent = 0;  // start from 0 after ARM
  Serial.println("[motor] ARMED");
}

void disarmMotor(const char* reason) {
  isArmed = false;
  motorPercent = 0;   // off NOW, no ramp
  targetPercent = 0;
  Serial.printf("[motor] DISARMED: %s\n", reason);
}

const char* armText() {
  return isArmed ? "ARMED" : "DISARMED";
}

// percent 0..100 -> PWM duty 0..255
void setMotorPercent(int percent) {
  int duty = map(percent, 0, 100, 0, 255);
  analogWrite(MOTOR_PIN, duty);
}

// every loop: decide the goal (priority), then ramp toward it.
// The ONLY place that drives the motor pin.
void applyMotor(unsigned long now) {
  // ---- priority: weak -> strong, last line wins ----
  int goal = targetPercent;                                      // 4. what the user wants
  if (state == STATE_LOW) goal = min(goal, LOW_LIMIT_PERCENT);   // 3. LOW: cap 50 %
  if (!isArmed) goal = 0;                                        // 2. disarmed: 0
  if (state == STATE_CRITICAL && isArmed) {                      // 1. CRITICAL: disarm
    disarmMotor("CRITICAL");
    goal = 0;
  }

  // ---- ramp: move motorPercent one step toward goal ----
  if (now - lastRampMs >= RAMP_INTERVAL_MS) {
    lastRampMs = now;
    if (motorPercent < goal) {
      motorPercent += RAMP_UP_STEP;
      motorPercent = (motorPercent > goal) ? goal : motorPercent;  // don't overshoot
    } else if (motorPercent > goal) {
      motorPercent -= RAMP_DOWN_STEP;
      motorPercent = (motorPercent < goal) ? goal : motorPercent;  // don't overshoot
    }
    setMotorPercent(motorPercent);
  }
}


// ---------- Web helpers ----------

bool isNumber(String text) {
  if (text.length() == 0) {
    return false;
  }
  for (int i = 0; i < text.length(); i++) {
    if (!isDigit(text[i])) {
      return false;
    }
  }
  return true;
}

// after a button command: go back to "/" so F5 doesn't resend the command
void redirectHome() {
  server.sendHeader("Location", "/");
  server.send(303);
}

// one line of live numbers, used by the page and by /status
String statusText() {
  String text = "Battery: " + String(batteryMv / 1000.0) + " V  " + String(percentFromMv(batteryCurve, batteryMv)) + " %  " + stateText(state);
  text += "  |  Motor: " + String(armText()) + "  now " + String(motorPercent) + " % (target " + String(targetPercent) + " %)";
  return text;
}

String buildPage() {
  String page = "<meta name='viewport' content='width=device-width'>";
  page += "<h1 style='text-align:center'>MOTOR</h1>";

  // status line: filled now, then refreshed every 1 s by the script at the bottom
  page += "<p id='status'>" + statusText() + "</p>";

  // controls
  page += "<p><a href='/motor/arm' style='font-size:30px'>ARM</a></p>";
  page += "Motor Speed: <input type='range' min='0' max='100' value='" + String(targetPercent) + "' autocomplete='off'";
  // while dragging: only the number next to the slider changes (no request).
  // on release: ONE request with the final value. The ramp makes the motor smooth anyway.
  page += " oninput='this.nextElementSibling.textContent=this.value'";
  page += " onchange='fetch(`/motor/speed?percent=${this.value}`)'>";
  page += " <span>" + String(targetPercent) + "</span> %";
  page += "<p><a href='/motor/stop' style='color:red;font-size:40px'>STOP</a></p>";

  // every 1000 ms (don't go much faster: the ESP32 answers one request at a time): ask /status for fresh text and put it into the status line (no page reload)
  page += "<script>setInterval(() => fetch('/status').then(r => r.text())"
          ".then(t => document.getElementById('status').textContent = t), 1000);</script>";
  return page;
}


// ---------- Web handlers (only STORE, never drive the motor) ----------

void handleRoot() {
  Serial.println("[req] /");
  server.send(200, "text/html", buildPage());
}

// /status  (asked by the page every 1 s; no Serial print, it would flood the log)
void handleStatus() {
  server.send(200, "text/plain", statusText());
}

// /motor/speed?percent=N  (called by the slider's fetch, so reply plain "ok")
void handleMotorSpeed() {
  if (!isArmed) {
    Serial.println("[motor] ignored: disarmed");
    server.send(200, "text/plain", "ok");
    return;
  }
  if (!server.hasArg("percent")) {
    Serial.println("[motor] rejected: percent missing");
    server.send(400, "text/plain", "[motor] rejected, input missing");
    return;
  }
  String percentText = server.arg("percent");
  int newPercent = percentText.toInt();
  if (!isNumber(percentText) || newPercent < 0 || newPercent > 100) {
    Serial.printf("[motor] rejected: %s (must be 0..100)\n", percentText.c_str());
    server.send(400, "text/plain", "[motor] rejected, percent must be 0..100");
    return;
  }
  Serial.printf("[motor] accepted, target %d -> %d %%\n", targetPercent, newPercent);
  targetPercent = newPercent;
  server.send(200, "text/plain", "ok");
}

// /motor/arm  (refused while CRITICAL; pressing again while armed does nothing)
void handleArm() {
  if (state == STATE_CRITICAL) {
    Serial.println("[motor] arm refused: battery CRITICAL");
    server.send(400, "text/plain", "[motor] rejected, battery CRITICAL");
    return;
  }
  if (!isArmed) {
    armMotor();
  }
  redirectHome();
}

// /motor/stop  (kill switch)
void handleMotorStop() {
  disarmMotor("STOP");
  redirectHome();
}

void handleMissing() {
  Serial.println("[404] " + server.uri());
  String reply = "Not found: " + server.uri();
  server.send(404, "text/plain", reply);
}


// ---------- Main ----------

void setup() {
  Serial.begin(115200);
  pinMode(MOTOR_PIN, OUTPUT);
  setMotorPercent(0);
  for (int i = 0; i < ledCount; i++) {
    pinMode(ledPins[i], OUTPUT);
  }
  pinMode(BUZZER_PIN, OUTPUT);

  wifiStart(WIFI_SSID, WIFI_PASSWORD);
  server.on("/", handleRoot);  // name of the function, NO ()
  server.on("/motor/speed", handleMotorSpeed);
  server.on("/motor/arm", handleArm);
  server.on("/motor/stop", handleMotorStop);
  server.on("/status", handleStatus);
  server.onNotFound(handleMissing);
}

void loop() {
  unsigned long now = millis();

  // --- WiFi: start server when ONLINE, disarm when we leave ONLINE ---
  wifiUpdate();
  WifiState wifiState = wifiGetState();  // state NOW
  if (wifiState != lastState) {          // state just changed
    Serial.printf("state %d -> %d\n", lastState, wifiState);
    if (wifiState == WIFI_ONLINE) {
      MDNS.begin("duy-motor");
      server.begin();
      Serial.print("-> ONLINE, open http://");
      Serial.print(WiFi.localIP());
      Serial.println("  or http://duy-motor.local");
    } else if (lastState == WIFI_ONLINE) {
      disarmMotor("wifi lost");
    }
    lastState = wifiState;
  }

  // --- Battery guard: read, update state, print on change ---
  if (now - lastReadMs >= BATTERY_READ_INTERVAL_MS) {
    lastReadMs = now;
    batteryMv = readBatteryMv();

    BatteryState oldState = state;
    updateBatteryState(batteryMv, now);
    if (state != oldState) {
      Serial.printf("[guard] %s -> %s at %.3f V\n", stateText(oldState), stateText(state), batteryMv / 1000.0);
    }
  }
  if (now - lastPrintMs >= PRINT_BATTERY_INTERVAL_MS) {
    lastPrintMs = now;
    printBattery(batteryMv, percentFromMv(batteryCurve, batteryMv));
  }
  showLeds();
  runStateOutputs(now);

  // --- Motor + web ---
  applyMotor(now);
  if (wifiIsOnline()) {
    server.handleClient();
  }
}
