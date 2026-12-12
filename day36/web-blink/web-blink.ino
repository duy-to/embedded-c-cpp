#include <DuyWifi.h>
#include <WiFi.h>
#include <secrets.h>
#include "WebServer.h"
#include <ESPmDNS.h>

// web-led + yellow LED blink rate (50..2000 ms) and green brightness (0..100 %) set from phone forms.

WebServer server(80);

WifiState lastState = WIFI_CONNECTING;

const int GREEN_PIN = 17;
const int RED_PIN = 18;
const int YELLOW_PIN = 16;
unsigned long yellowBlinkInterval = 500;  //MS
unsigned long lastBlink = 0;
bool isYellowOn = false;
// Written by handleBrightness, read by showGreen + buildPage
int greenLedBrightness = 100;  //0%-100%

//written by handleLedOn/handleLedOff, read by showGreen + buildPage
bool isGreenOn = false;

// ONE place that drives the green LED. ON = brightness %, OFF = 0. Only analogWrite on this pin.
void showGreen() {
  int pwm = map(greenLedBrightness, 0, 100, 0, 255);
  pwm = constrain(pwm, 0, 255);
  analogWrite(GREEN_PIN, isGreenOn ? pwm : 0);
}

//handle yellow led blinks
void handleBlink() {
  if (!server.hasArg("milliseconds")) {
    server.send(400, "text/plain", "ms missing");
    return;
  }
  int interval = server.arg("milliseconds").toInt();
  if (interval < 50 || interval > 2000) {
    server.send(400, "text/plain", "ms must be 50..2000");
    Serial.printf("%s rejected %d\n", server.uri().c_str(), interval);
    return;
  }
  Serial.printf("%s blink %lu -> %d ms\n", server.uri().c_str(), yellowBlinkInterval, interval);
  yellowBlinkInterval = interval;
  server.send(200, "text/html", buildPage());
}

//handle green led brightness
void handleBrightness() {
  if (!server.hasArg("brightness")) {
    server.send(400, "text/plain", "No brightness set");
    return;
  }
  int brightness = server.arg("brightness").toInt();
  if (brightness < 0 || brightness > 100) {
    server.send(400, "text/plain", "brightness must be 0 to 100");
    Serial.printf("%s rejected %d\n", server.uri().c_str(), brightness);
    return;
  }
  // %% prints one % sign
  Serial.printf("%s brightness %d -> %d %%\n", server.uri().c_str(), greenLedBrightness, brightness);
  greenLedBrightness = brightness;
  showGreen();  // apply new brightness now (if LED is ON)
  server.send(200, "text/html", buildPage());
}

void handleLedOn() {
  Serial.println("[web] /on -> LED ON");
  isGreenOn = true;
  showGreen();
  server.send(200, "text/html", buildPage());
}

void handleLedOff() {
  Serial.println("[web] /off -> LED OFF");
  isGreenOn = false;
  showGreen();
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
  page += " &nbsp;&nbsp;|&nbsp;&nbsp; ";  // 4 hard spaces between the links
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
  pinMode(YELLOW_PIN, OUTPUT);
  showStateRed(false);  //at boot we are not online yet -> red on
  showGreen();          // green starts OFF
  wifiStart(WIFI_SSID, WIFI_PASSWORD);
  server.on("/", handleRoot);  // name of the function, NO ()
  server.on("/led/on", handleLedOn);
  server.on("/led/off", handleLedOff);
  server.on("/led/blinks", handleBlink);
  server.on("/led/brightness", handleBrightness);
  server.onNotFound(handleMissing);
}

void loop() {
  wifiUpdate();
  WifiState wifiState = wifiGetState();  // state NOW
  unsigned long now = millis();
  if (wifiState != lastState) {  // state just changed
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
    if (now - lastBlink >= yellowBlinkInterval) {
      isYellowOn = !isYellowOn;
      lastBlink = now;
      digitalWrite(YELLOW_PIN, isYellowOn);
    }
    server.handleClient();
  }
}
