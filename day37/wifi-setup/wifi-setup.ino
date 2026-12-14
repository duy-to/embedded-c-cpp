/*
  wifi-setup (Day 37, M3)
  - Power-up: read WiFi name + password from flash ("wifiInfor").
  - Name saved      -> CONNECTING (red LED on) -> ONLINE (red LED off, prints IP).
  - No name saved, first OFFLINE, or GPIO4 held at power-up (clears flash)
                    -> PORTAL: own network "Duy-Setup", yellow LED blinks 250 ms,
                       phone opens 192.168.4.1, enters WiFi, Save -> flash -> restart after 2 s.
  - ONLINE: LED page at the board's IP: green on/off + brightness 0-100 %,
            yellow blink 50-2000 ms. Settings kept in flash ("savedLedValue").
  - Router lost while ONLINE: stay ONLINE, DuyWifi keeps retrying (no portal).
*/
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <DuyWifi.h>
#include <secrets.h>  // SETUP_AP_PASSWORD (private, never uploaded)

enum AppState { APP_CONNECTING,
                APP_ONLINE,
                APP_PORTAL };

AppState appState = APP_CONNECTING;

const int CLEAR_BUTTON_PIN = 4;  // held at power-up -> forget saved WiFi
const int RED_LED_PIN = 18;      // on = not online
const int YELLOW_LED_PIN = 16;   // PORTAL: 250 ms blink; ONLINE: user blink speed
const int GREEN_LED_PIN = 17;    // ONLINE: user on/off + brightness

Preferences prefs;
WebServer server(80);

// ----- WiFi setup -----
String wifiName;      // global: DuyWifi keeps a pointer to it
String wifiPassword;  // global: same reason
bool isRestartPending = false;
const unsigned long RESTART_DELAY_MS = 2000;
unsigned long restartRequestedMs = 0;
int lastPhoneCount = 0;

// ----- Yellow blink -----
const unsigned long PORTAL_BLINK_MS = 250;
unsigned long yellowBlinkInterval;  // ms, ONLINE, from flash
unsigned long lastYellowToggleMs = 0;
bool isYellowOn = false;

// ----- Green LED (written by handlers, read by showGreen + buildLedPage) -----
bool isGreenOn = false;
int greenLedBrightness;  // 0..100 %

// ================= Flash =================

void checkClearButton() {
  pinMode(CLEAR_BUTTON_PIN, INPUT_PULLUP);
  if (digitalRead(CLEAR_BUTTON_PIN) == LOW) {
    prefs.begin("wifiInfor", false);
    prefs.clear();
    prefs.end();
    Serial.println("[flash] cleared");
  }
}

void loadWifiSettings() {
  prefs.begin("wifiInfor", true);
  wifiName = prefs.getString("wifiName", "");
  wifiPassword = prefs.getString("wifiPassword", "");
  prefs.end();
  if (wifiName.length() == 0) {
    Serial.println("[flash] no wifi saved");
  } else {
    Serial.printf("[flash] ssid: %s\n", wifiName.c_str());  // never print the password
  }
}

void loadLedSettings() {
  prefs.begin("savedLedValue", true);
  yellowBlinkInterval = prefs.getULong("interval", 500);
  greenLedBrightness = prefs.getInt("brightness", 100);
  prefs.end();
  Serial.printf("[flash] blink %lu ms, brightness %d %%\n", yellowBlinkInterval, greenLedBrightness);
}

// ================= LEDs =================

void showGreen() {
  int pwm = map(greenLedBrightness, 0, 100, 0, 255);
  pwm = constrain(pwm, 0, 255);
  analogWrite(GREEN_LED_PIN, isGreenOn ? pwm : 0);
}

void blinkYellow(unsigned long now, unsigned long interval) {
  if (now - lastYellowToggleMs >= interval) {
    lastYellowToggleMs = now;
    isYellowOn = !isYellowOn;
    digitalWrite(YELLOW_LED_PIN, isYellowOn ? HIGH : LOW);
  }
}

// ================= Pages =================

String buildSetupPage() {
  String page = "<meta name='viewport' content='width=device-width'>";
  page += "<h1 style='text-align:center'> WIFI SETUP </h1>";
  page += "<form action='/login'>";
  page += "<p>Wifi Name: <input name='name' value='" + wifiName + "'></p>";
  page += "<p>Wifi Password: <input name='password' type='password'></p>";
  page += "<button>Save</button></form>";
  return page;
}

String buildLedPage() {
  String page = "<meta name='viewport' content='width=device-width'>";
  page += "<h1 style='text-align:center'> MY LED </h1>";
  page += "<p>Online as " + wifiName + "</p>";
  page += "<p> Green Led: ";
  page += isGreenOn ? "On" : "Off";
  page += "</p>";
  page += "<a href='/led/on'>Led ON</a>";
  page += " &nbsp;&nbsp;|&nbsp;&nbsp; ";
  page += "<a href='/led/off'>Led OFF</a>";
  page += "<form action='/led/blinks'>";
  page += "<p>Yellow blinks every <input name='milliseconds' value='" + String(yellowBlinkInterval) + "'> ms ";
  page += "<button>SET</button></p>";
  page += "</form>";
  page += "<form action='/led/brightness'>";
  page += "<p>Green led brightness: <input name='brightness' value='" + String(greenLedBrightness) + "'>% ";
  page += "<button>SET</button></p>";
  page += "</form>";
  return page;
}

// ================= Handlers =================

// "/" shows a different page per state
void handleRoot() {
  Serial.println("[req] /");
  if (appState == APP_ONLINE) {
    server.send(200, "text/html", buildLedPage());
  } else {
    server.send(200, "text/html", buildSetupPage());
  }
}

void handleLogin() {
  if (!server.hasArg("name") || !server.hasArg("password")) {
    server.send(400, "text/plain", "No Input?");
    return;
  }
  String newName = server.arg("name");
  String newPassword = server.arg("password");

  int nameLength = newName.length();
  int passLength = newPassword.length();
  if (nameLength == 0 || nameLength > 32) {
    server.send(400, "text/plain", "WiFi name must be 1..32 characters");
    return;
  }
  if ((passLength > 0 && passLength < 8) || passLength > 63) {
    server.send(400, "text/plain", "Password must be empty or 8..63 characters");
    return;
  }

  prefs.begin("wifiInfor", false);
  prefs.putString("wifiName", newName);
  prefs.putString("wifiPassword", newPassword);
  prefs.end();
  Serial.printf("[flash] saved ssid: %s\n", newName.c_str());

  isRestartPending = true;  // loop restarts after 2 s, so this reply gets out first
  restartRequestedMs = millis();
  server.send(200, "text/plain", "Saved. Restarting in 2 s");
}

void handleLedOn() {
  Serial.println("[web] /led/on");
  isGreenOn = true;
  showGreen();
  server.send(200, "text/html", buildLedPage());
}

void handleLedOff() {
  Serial.println("[web] /led/off");
  isGreenOn = false;
  showGreen();
  server.send(200, "text/html", buildLedPage());
}

void handleBlink() {
  if (!server.hasArg("milliseconds")) {
    server.send(400, "text/plain", "ms missing");
    return;
  }
  int interval = server.arg("milliseconds").toInt();
  if (interval < 50 || interval > 2000) {
    server.send(400, "text/plain", "ms must be 50..2000");
    return;
  }
  Serial.printf("[web] blink %lu -> %d ms\n", yellowBlinkInterval, interval);
  yellowBlinkInterval = interval;
  prefs.begin("savedLedValue", false);
  prefs.putULong("interval", interval);
  prefs.end();
  server.send(200, "text/html", buildLedPage());
}

void handleBrightness() {
  if (!server.hasArg("brightness")) {
    server.send(400, "text/plain", "brightness missing");
    return;
  }
  int brightness = server.arg("brightness").toInt();
  if (brightness < 0 || brightness > 100) {
    server.send(400, "text/plain", "brightness must be 0..100");
    return;
  }
  Serial.printf("[web] brightness %d -> %d %%\n", greenLedBrightness, brightness);
  greenLedBrightness = brightness;
  showGreen();
  prefs.begin("savedLedValue", false);
  prefs.putInt("brightness", brightness);
  prefs.end();
  server.send(200, "text/html", buildLedPage());
}

void handleMissing() {
  Serial.println("[404] " + server.uri());
  server.send(404, "text/plain", "Not found: " + server.uri());
}

// ================= States (each runs ONCE on entry) =================

void startPortal() {
  Serial.println("[state] PORTAL: join Duy-Setup, open http://192.168.4.1");
  digitalWrite(RED_LED_PIN, HIGH);
  analogWrite(GREEN_LED_PIN, 0);
  WiFi.mode(WIFI_AP);
  bool isUp = WiFi.softAP("Duy-Setup", SETUP_AP_PASSWORD);  // password must be 8..63 chars
  if (!isUp) {
    Serial.println("[ap] failed");
  }
  server.begin();
  appState = APP_PORTAL;
}

void startConnecting() {
  Serial.printf("[state] CONNECTING to %s\n", wifiName.c_str());
  digitalWrite(RED_LED_PIN, HIGH);
  digitalWrite(YELLOW_LED_PIN, LOW);
  analogWrite(GREEN_LED_PIN, 0);
  wifiStart(wifiName.c_str(), wifiPassword.c_str());
  appState = APP_CONNECTING;
}

void enterOnline() {
  Serial.printf("[state] ONLINE, open http://%s\n", WiFi.localIP().toString().c_str());
  digitalWrite(RED_LED_PIN, LOW);
  showGreen();
  server.begin();
  appState = APP_ONLINE;
}

// ================= Main =================

void setup() {
  Serial.begin(115200);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);

  checkClearButton();
  loadWifiSettings();
  loadLedSettings();

  server.on("/", handleRoot);  // function name, NO ()
  server.on("/login", handleLogin);
  server.on("/led/on", handleLedOn);
  server.on("/led/off", handleLedOff);
  server.on("/led/blinks", handleBlink);
  server.on("/led/brightness", handleBrightness);
  server.onNotFound(handleMissing);

  if (wifiName.length() == 0) {
    startPortal();
  } else {
    startConnecting();
  }
}

void loop() {
  unsigned long now = millis();

  if (isRestartPending && now - restartRequestedMs >= RESTART_DELAY_MS) {
    ESP.restart();
  }

  switch (appState) {
    case APP_CONNECTING:
      wifiUpdate();
      if (wifiGetState() == WIFI_ONLINE) {
        enterOnline();
      } else if (wifiGetState() == WIFI_OFFLINE) {
        startPortal();  // first OFFLINE before ever being online -> wrong password / no network
      }
      break;

    case APP_ONLINE:
      wifiUpdate();  // router lost -> DuyWifi retries by itself, we stay ONLINE
      server.handleClient();
      blinkYellow(now, yellowBlinkInterval);
      break;

    case APP_PORTAL: {
      server.handleClient();  // never wifiUpdate() here: it would leave AP mode
      blinkYellow(now, PORTAL_BLINK_MS);
      int phoneCount = WiFi.softAPgetStationNum();
      if (phoneCount != lastPhoneCount) {  // print only on change
        Serial.printf("[ap] phones: %d\n", phoneCount);
        lastPhoneCount = phoneCount;
      }
      break;
    }
  }
}
