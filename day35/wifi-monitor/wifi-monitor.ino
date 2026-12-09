// wifi-monitor: WiFi connection state machine with status LEDs
// - CONNECTING: yellow LED blinks, a dot every second, gives up after 15 s
// - ONLINE: green LED, prints RSSI every 2 s
// - OFFLINE: red LED, retries every 10 s (or goes ONLINE if the library reconnects)
// - One Serial line per state change, with how long the previous state lasted
// No while/delay: loop() keeps running so LEDs and checks never freeze.

#include <WiFi.h>
#include "secrets.h"

enum WifiState { WIFI_CONNECTING,
                 WIFI_ONLINE,
                 WIFI_OFFLINE };

const int RED_LED_PIN = 18;
const int YELLOW_LED_PIN = 16;
const int GREEN_LED_PIN = 17;
const int LED_PINS[] = { RED_LED_PIN, YELLOW_LED_PIN, GREEN_LED_PIN };
const int LED_COUNT = sizeof(LED_PINS) / sizeof(LED_PINS[0]);

const unsigned long WIFI_TIMEOUT_MS = 15000;
const unsigned long RETRY_INTERVAL_MS = 10000;
const unsigned long BLINK_INTERVAL_MS = 250;
const unsigned long RSSI_INTERVAL_MS = 2000;
const unsigned long DOT_INTERVAL_MS = 1000;

WifiState wifiState = WIFI_CONNECTING;
unsigned long stateStartMs = 0;  // when we entered the current state
unsigned long lastBlinkMs = 0;
bool isYellowOn = false;
unsigned long lastRssiMs = 0;
unsigned long lastDotMs = 0;

// How long we have been in the current state
float secondsInState() {
  return (millis() - stateStartMs) / 1000.0;
}

void printDot() {
  if (millis() - lastDotMs >= DOT_INTERVAL_MS) {
    lastDotMs = millis();
    Serial.print(".");
  }
}

void printRssi() {
  if (millis() - lastRssiMs >= RSSI_INTERVAL_MS) {
    lastRssiMs = millis();
    Serial.printf("RSSI: %d dBm\n", WiFi.RSSI());
  }
}

// Call right after changing wifiState: one LED per state, yellow is blinked separately
void showStateLeds() {
  digitalWrite(GREEN_LED_PIN, wifiState == WIFI_ONLINE);
  digitalWrite(RED_LED_PIN, wifiState == WIFI_OFFLINE);
  digitalWrite(YELLOW_LED_PIN, LOW);
  isYellowOn = false;
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < LED_COUNT; i++) {
    pinMode(LED_PINS[i], OUTPUT);
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);  // once here; retries happen in OFFLINE
  stateStartMs = millis();
  showStateLeds();
  Serial.print("-> CONNECTING");
}

void loop() {
  unsigned long now = millis();
  bool isConnected = (WiFi.status() == WL_CONNECTED);

  switch (wifiState) {
    case WIFI_CONNECTING:
      // blink yellow + print a dot each second
      if (now - lastBlinkMs >= BLINK_INTERVAL_MS) {
        lastBlinkMs = now;
        isYellowOn = !isYellowOn;
        digitalWrite(YELLOW_LED_PIN, isYellowOn);
      }
      printDot();

      // connected
      if (isConnected) {
        Serial.printf("\nCONNECTING -> ONLINE in %.1f s\n", secondsInState());
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        Serial.printf("RSSI: %d dBm\n", WiFi.RSSI());
        Serial.print("MAC: ");
        Serial.println(WiFi.macAddress());
        wifiState = WIFI_ONLINE;
        stateStartMs = now;
        showStateLeds();
      }
      // waited 15 s, still not connected
      else if (now - stateStartMs >= WIFI_TIMEOUT_MS) {
        Serial.printf("\nCONNECTING -> OFFLINE (timeout %.1f s), status = %d\n",
                      secondsInState(), WiFi.status());
        wifiState = WIFI_OFFLINE;
        stateStartMs = now;
        showStateLeds();
      }
      break;

    case WIFI_ONLINE:
      printRssi();

      // connection lost
      if (!isConnected) {
        Serial.printf("ONLINE -> OFFLINE (lost after %.1f s)\n", secondsInState());
        wifiState = WIFI_OFFLINE;
        stateStartMs = now;
        showStateLeds();
      }
      break;

    case WIFI_OFFLINE:
      // the library reconnected by itself
      if (isConnected) {
        Serial.printf("OFFLINE -> ONLINE (connected after %.1f s)\n", secondsInState());
        wifiState = WIFI_ONLINE;
        stateStartMs = now;
        showStateLeds();
      }
      // waited 10 s: try again ourselves
      else if (now - stateStartMs >= RETRY_INTERVAL_MS) {
        Serial.print("RECONNECTING");
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        wifiState = WIFI_CONNECTING;
        stateStartMs = now;
        showStateLeds();
      }
      break;
  }
}
