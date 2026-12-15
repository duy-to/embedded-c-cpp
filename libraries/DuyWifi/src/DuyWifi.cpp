#include "DuyWifi.h"
#include <WiFi.h>

static const unsigned long WIFI_TIMEOUT_MS = 15000;
static const unsigned long RETRY_INTERVAL_MS = 10000;

static const char* savedSsid = nullptr;   // kept for retries
static const char* savedPass = nullptr;
static WifiState wifiState = WIFI_CONNECTING;
static unsigned long stateStartMs = 0;    // when we entered the current state

static void enterState(WifiState newState) {
  wifiState = newState;
  stateStartMs = millis();
}

void wifiStart(const char* ssid, const char* pass) {
  savedSsid = ssid;
  savedPass = pass;
  WiFi.mode(WIFI_STA);
  WiFi.begin(savedSsid, savedPass);
  enterState(WIFI_CONNECTING);
}

void wifiUpdate() {
  unsigned long now = millis();
  bool isConnected = (WiFi.status() == WL_CONNECTED);

  switch (wifiState) {
    case WIFI_CONNECTING:
      if (isConnected) {
        enterState(WIFI_ONLINE);
      } else if (now - stateStartMs >= WIFI_TIMEOUT_MS) {
        enterState(WIFI_OFFLINE);
      }
      break;

    case WIFI_ONLINE:
      if (!isConnected) {
        enterState(WIFI_OFFLINE);
      }
      break;

    case WIFI_OFFLINE:
      if (isConnected) {                        // the library reconnected by itself
        enterState(WIFI_ONLINE);
      } else if (now - stateStartMs >= RETRY_INTERVAL_MS) {   // try again ourselves
        WiFi.disconnect();
        WiFi.begin(savedSsid, savedPass);
        enterState(WIFI_CONNECTING);
      }
      break;
  }
}

WifiState wifiGetState() {
  return wifiState;
}

bool wifiIsOnline() {
  return wifiState == WIFI_ONLINE;
}

float wifiSecondsInState() {
  return (millis() - stateStartMs) / 1000.0;
}
