// Battery guard: reads VIN (fake LiPo via pot + 10k/10k divider on GPIO35),
// decides OK / LOW / CRITICAL with 2 s hold + hysteresis, shows LEDs + buzzer,
// cuts the motor in CRITICAL (latched until reset).

// ===== 1. Pins =====
const int VIN_SENSE_PIN  = 35;
const int MOTOR_PIN      = 32;
const int GREEN_LED_PIN  = 17;
const int YELLOW_LED_PIN = 16;
const int RED_LED_PIN    = 18;
const int BUZZER_PIN     = 19;

const int ledPins[] = { GREEN_LED_PIN, YELLOW_LED_PIN, RED_LED_PIN };
const int ledCount  = sizeof(ledPins) / sizeof(ledPins[0]);

// ===== 2. Thresholds (mV) =====
const int LOW_ENTER_MV      = 3500;  // below this for HOLD_MS -> LOW
const int LOW_EXIT_MV       = 3600;  // above this for HOLD_MS -> back to OK
const int CRITICAL_ENTER_MV = 3300;  // below this for HOLD_MS -> CRITICAL (latched)

// ===== 3. Timing (ms) =====
const unsigned long HOLD_MS                   = 2000;
const unsigned long BATTERY_READ_INTERVAL_MS  = 100;
const unsigned long PRINT_BATTERY_INTERVAL_MS = 1000;
const unsigned long YELLOW_BLINK_INTERVAL_MS  = 500;   // toggle every 500 ms = 1 Hz
const unsigned long LOW_HORN_INTERVAL_MS      = 5000;
const unsigned long CRITICAL_HORN_INTERVAL_MS = 1000;
const unsigned long LOW_BEEP_MS               = 100;
const unsigned long CRITICAL_BEEP_MS          = 200;

// ===== 4. Buzzer / ADC =====
const int BUZZER_FREQ_HZ  = 2000;
const int AVERAGE_SAMPLES = 16;
const int DIVIDER_RATIO   = 2;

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

// ===== 6. State =====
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

// ---------- Functions ----------

const char* stateText(BatteryState currentState) {
  switch (currentState) {
    case STATE_OK:       return "OK";
    case STATE_LOW:      return "LOW";
    case STATE_CRITICAL: return "CRITICAL";
    default:             return "?";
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
      analogWrite(MOTOR_PIN, 0);
      if (now - lastHornMs >= CRITICAL_HORN_INTERVAL_MS) {
        lastHornMs = now;
        tone(BUZZER_PIN, BUZZER_FREQ_HZ, CRITICAL_BEEP_MS);
      }
      break;
  }
}

// ---------- Main ----------

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < ledCount; i++) {
    pinMode(ledPins[i], OUTPUT);
  }
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(MOTOR_PIN, OUTPUT);
}

void loop() {
  unsigned long now = millis();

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
}
