#include <DuyWifi.h>
#include <WiFi.h>
#include <secrets.h>
#include "WebServer.h"
#include <ESPmDNS.h>

// Web throttle: slider on the phone sets motor speed (LED on GPIO32 for now), STOP link.
// Open http://<board IP>/ or http://duy-motor.local on the same WiFi.
WebServer server(80);
int motorPercent = 0;
WifiState lastState = WIFI_CONNECTING;
const int MOTOR_PIN = 32;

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

void handleMotorSpeed() {
  if (!server.hasArg("percent")) {
    Serial.println("[motor] rejected: percent missing");
    server.send(400, "text/plain", "[motor] rejected, input missing");
    return;
  }
  String percentText = server.arg("percent");
  int newPercent = percentText.toInt();
  if (!isNumber(percentText) || newPercent < 0 || newPercent > 100) {
    server.send(400, "text/plain", "[motor] rejected, percent must be 0..100");
    Serial.printf("[motor] rejected: %s (must be 0..100)\n", percentText.c_str());
    return;
  }
  Serial.printf("[motor] accepted, %d -> %d %%\n", motorPercent, newPercent);
  motorPercent = newPercent;
  setMotorPercent(motorPercent);
  server.send(200, "text/html", buildPage());
}

void handleMotorStop() {
  Serial.printf("[motor] STOP %d -> 0 %%\n", motorPercent);
  motorPercent = 0;
  setMotorPercent(0);
  server.send(200, "text/html", buildPage());
}

void setMotorPercent(int percent) {
  int duty = map(percent, 0, 100, 0, 255);
  analogWrite(MOTOR_PIN, duty);
}

void handleRoot() {
  Serial.println("[req] /");
  server.send(200, "text/html", buildPage());
}

String buildPage() {
  String page = "<meta name='viewport' content='width=device-width'>";
  page += "<h1 style='text-align:center'>MOTOR</h1>";
  page += "<p> MOTOR SPEED: ";
  page += String(motorPercent) + "%";
  page += "</p>";
  page += "<p>";
  page += "<form action='/motor/speed'>";
  page += "Motor Speed: <input type='range' name='percent' min='0' max='100' value='" + String(motorPercent) + "' onchange='this.form.submit()'>";
  page += "</form>";
  page += "</p>";
  page += "<p>";
  page += "<a href='/motor/stop' style='color:red;font-size:40px'>STOP</a>";
  page += "</p>";
  return page;
}

void handleMissing() {
  Serial.println("[404] " + server.uri());
  String reply = "Not found: " + server.uri();
  server.send(404, "text/plain", reply);
}

void setup() {
  Serial.begin(115200);
  pinMode(MOTOR_PIN, OUTPUT);
  setMotorPercent(0);
  wifiStart(WIFI_SSID, WIFI_PASSWORD);
  server.on("/", handleRoot);  // name of the function, NO ()
  server.on("/motor/speed", handleMotorSpeed);
  server.on("/motor/stop", handleMotorStop);
  server.onNotFound(handleMissing);
}

void loop() {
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
    }
    lastState = wifiState;
  }
  if (wifiIsOnline()) {
    server.handleClient();
  }
}
