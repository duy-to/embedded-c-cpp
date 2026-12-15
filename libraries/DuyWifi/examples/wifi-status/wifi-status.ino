// wifi-status: DuyWifi example
// - Keeps the board on WiFi (library), prints one line per state change (sketch)
// - LEDs: yellow blinks while CONNECTING, green ONLINE, red OFFLINE

#include <DuyWifi.h>
#include <secrets.h>      // your own private file: WIFI_SSID, WIFI_PASSWORD

const int RED_LED_PIN = 18;
const int YELLOW_LED_PIN = 16;
const int GREEN_LED_PIN = 17;
const unsigned long BLINK_INTERVAL_MS = 250;

WifiState lastState = WIFI_CONNECTING;
unsigned long lastBlinkMs = 0;
bool isYellowOn = false;

const char* stateText(WifiState state) {
  switch (state) {
    case WIFI_CONNECTING: return "CONNECTING";
    case WIFI_ONLINE:     return "ONLINE";
    default:              return "OFFLINE";
  }
}

void showStateLeds(WifiState state) {
  digitalWrite(GREEN_LED_PIN, state == WIFI_ONLINE);
  digitalWrite(RED_LED_PIN, state == WIFI_OFFLINE);
  digitalWrite(YELLOW_LED_PIN, LOW);
  isYellowOn = false;
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  wifiStart(WIFI_SSID, WIFI_PASSWORD);
  showStateLeds(WIFI_CONNECTING);
  Serial.println("-> CONNECTING");
}

void loop() {
  unsigned long now = millis();
  wifiUpdate();
  WifiState state = wifiGetState();

  // edge: state just changed
  if (state != lastState) {
    Serial.printf("%s -> %s\n", stateText(lastState), stateText(state));
    lastState = state;
    showStateLeds(state);
  }

  // blink yellow while connecting
  if (state == WIFI_CONNECTING && now - lastBlinkMs >= BLINK_INTERVAL_MS) {
    lastBlinkMs = now;
    isYellowOn = !isYellowOn;
    digitalWrite(YELLOW_LED_PIN, isYellowOn);
  }
}
