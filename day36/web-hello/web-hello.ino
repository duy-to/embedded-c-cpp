// First web page from the ESP32: open http://<board IP>/ on a phone on the same WiFi.
// Needs my DuyWifi library. secrets.h (WIFI_SSID, WIFI_PASSWORD) is private and
// not uploaded: see secrets.example.h for the format.
#include <DuyWifi.h>
#include <WiFi.h>
#include <secrets.h>
#include "WebServer.h"

WebServer server(80);

WifiState lastState = WIFI_CONNECTING;

void handleRoot() {
  unsigned long upSeconds = millis() / 1000;
  String reply = "Hello from ESP32, up " + String(upSeconds) + " s";
  Serial.println("[req] /");
  server.send(200, "text/plain", reply);
}

void handleMissing() {
  Serial.println("[404] " + server.uri());
  String reply = "Not found: " + server.uri();
  server.send(404, "text/plain", reply);
}

void setup() {
  Serial.begin(115200);
  wifiStart(WIFI_SSID, WIFI_PASSWORD);
  server.on("/", handleRoot);  // name of the function, NO ()
  server.onNotFound(handleMissing);
}

void loop() {
  wifiUpdate();
  WifiState wifiState = wifiGetState();  // state NOW
  if (wifiState != lastState) {          // state just changed
    Serial.printf("state %d -> %d\n", lastState, wifiState);
    if (wifiState == WIFI_ONLINE) {
      server.begin();
      Serial.print("-> ONLINE, open http://");
      Serial.println(WiFi.localIP());
    }
    lastState = wifiState;
  }

  if (wifiIsOnline()) {
    server.handleClient();
  }
}
