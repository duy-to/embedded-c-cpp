#include <DuyWifi.h>
#include <WiFi.h>
#include <secrets.h>
#include "WebServer.h"
#include <ESPmDNS.h>

// Phone web page: green LED ON/OFF with real state, red LED on while not online.
// Open http://<board IP>/ or http://duy-led.local on the same WiFi.

WebServer server(80);

WifiState lastState = WIFI_CONNECTING;

const int GREEN_PIN = 17;
const int RED_PIN = 18;
//written by handleLedOn/handleLedOff, read by buildPage
bool isGreenOn = false;

void handleLedOn() {
  Serial.println("[web] /on -> LED ON");
  isGreenOn = true;
  digitalWrite(GREEN_PIN, isGreenOn);
  server.send(200, "text/html", buildPage());
}

void handleLedOff() {
  Serial.println("[web] /off -> LED OFF");
  isGreenOn = false;
  digitalWrite(GREEN_PIN, isGreenOn);
  server.send(200, "text/html", buildPage());
}

void handleRoot() {
  Serial.println("[req] /");
  server.send(200, "text/html", buildPage());
}

String buildPage() {
  String page = "<meta name='viewport' content='width=device-width'>";
  page += "<h1 style='text-align:center'> MY LED </h1>";
  page += "<p> Green Led: ";
  page += isGreenOn ? "On" : "Off";
  page += "</p>";
  page += "<a href='/led/on'>Led ON</a>";
  page += " &nbsp;&nbsp;|&nbsp;&nbsp; ";  // hard spaces between the links
  page += "<a href='/led/off'>Led OFF</a>";
  return page;
}

void handleMissing() {
  Serial.println("[404] " + server.uri());
  String reply = "Not found: " + server.uri();
  server.send(404, "text/plain", reply);
}

//red ON when NOT online
void showStateRed(bool isOnline) {
  digitalWrite(RED_PIN, !isOnline);
}

void setup() {
  Serial.begin(115200);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  showStateRed(false);  //at boot we are not online yet -> red on
  wifiStart(WIFI_SSID, WIFI_PASSWORD);
  server.on("/", handleRoot);  // name of the function, NO ()
  server.on("/led/on", handleLedOn);
  server.on("/led/off", handleLedOff);
  server.onNotFound(handleMissing);
}

void loop() {
  wifiUpdate();
  WifiState wifiState = wifiGetState();  // state NOW
  if (wifiState != lastState) {          // state just changed
    Serial.printf("state %d -> %d\n", lastState, wifiState);
    showStateRed(wifiState == WIFI_ONLINE);
    if (wifiState == WIFI_ONLINE) {
      MDNS.begin("duy-led");
      server.begin();
      Serial.print("-> ONLINE, open http://");
      Serial.print(WiFi.localIP());
      Serial.println("  or http://duy-led.local");
    }
    lastState = wifiState;
  }

  if (wifiIsOnline()) {
    server.handleClient();
  }
}
