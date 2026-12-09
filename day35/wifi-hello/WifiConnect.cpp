#include "WifiConnect.h"
#include <WiFi.h>

static const unsigned long WIFI_TIMEOUT_MS = 15000;
static const unsigned long DOT_INTERVAL_MS = 1000;
static const unsigned long RSSI_CHECK_MS = 2000;

static unsigned long lastCheck = 0;  // global: next call still needs it

void scanWiFiNetworks() {
  WiFi.mode(WIFI_STA);
  int count = WiFi.scanNetworks();
  Serial.printf("Found %d Networks.\n", count);
  for (int i = 0; i < count; i++) {
    Serial.print(WiFi.SSID(i));
    Serial.print("  ");
    Serial.print(WiFi.RSSI(i));
    Serial.println(" dBm");
  }
}

void connectWifi(const char* ssid, const char* pass) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  Serial.print("Connecting to ");
  Serial.print(ssid);

  unsigned long startMs = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startMs < WIFI_TIMEOUT_MS) {
    Serial.print(".");
    delay(DOT_INTERVAL_MS);
  }

  float connectSeconds = (millis() - startMs) / 1000.0;
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nConnected in %.1f s\n", connectSeconds);
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Serial.printf("RSSI: %d dBm\n", WiFi.RSSI());
    Serial.print("MAC: ");
    Serial.println(WiFi.macAddress());
  } else {
    Serial.printf("\nWiFi failed, status = %d\n", WiFi.status());
  }
}

void printRssi() {
  if (millis() - lastCheck >= RSSI_CHECK_MS) {
    lastCheck = millis();
    Serial.printf("RSSI: %d dBm\n", WiFi.RSSI());
  }
}
