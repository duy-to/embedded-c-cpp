// wifi-meter: handheld WiFi signal meter on an SSD1306 OLED
// - Same state machine, LEDs and Serial lines as wifi-monitor:
//   CONNECTING (yellow blinks, 15 s timeout), ONLINE (green), OFFLINE (red, retry every 10 s)
// - OLED redrawn every 500 ms in every state: network name + signal bars (0-4),
//   state, and when ONLINE: IP, RSSI in dBm, "up mm:ss" (time since joining)
// - Bars: >= -50 dBm 4, >= -60 3, >= -70 2, >= -80 1, below 0
// No while/delay: loop() keeps running so LEDs, checks and drawing never freeze.

#include <WiFi.h>
#include "secrets.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;
const byte OLED_ADDRESS = 0x3C;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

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
unsigned long lastDrawMs = 0;
const unsigned long DRAW_INTERVAL_MS = 500;

// RSSI thresholds (dBm): at or above this value -> that many bars
const int RSSI_4_BARS_DBM = -50;
const int RSSI_3_BARS_DBM = -60;
const int RSSI_2_BARS_DBM = -70;
const int RSSI_1_BAR_DBM = -80;  // below this -> 0 bars

// Signal bars, top-right corner (yellow area, rows 0-15)
const int BAR_COUNT = 4;
const int BAR_LEFT_X = 100;   // x of the first (shortest) bar
const int BAR_WIDTH = 5;
const int BAR_GAP = 2;
const int BAR_FLOOR_Y = 16;   // the row just below the bars
const int BAR_STEP_H = 4;     // each bar is 4 px taller than the previous

int rssiToBars(int rssi) {
  if (rssi >= RSSI_4_BARS_DBM) {
    return 4;
  } else if (rssi >= RSSI_3_BARS_DBM) {
    return 3;
  } else if (rssi >= RSSI_2_BARS_DBM) {
    return 2;
  } else if (rssi >= RSSI_1_BAR_DBM) {
    return 1;
  } else {
    return 0;
  }
}

void drawBars(int bars) {
  for (int i = 0; i < BAR_COUNT; i++) {
    int x = BAR_LEFT_X + i * (BAR_WIDTH + BAR_GAP);  // move right for each bar
    int h = (i + 1) * BAR_STEP_H;                    // 4, 8, 12, 16 px tall
    int y = BAR_FLOOR_Y - h;                         // top edge, so bottoms line up
    if (i < bars) {
      display.fillRect(x, y, BAR_WIDTH, h, SSD1306_WHITE);  // lit bar
    } else {
      display.drawRect(x, y, BAR_WIDTH, h, SSD1306_WHITE);  // empty outline
    }
  }
}

// Enum -> text for the OLED
const char* stateText() {
  switch (wifiState) {
    case WIFI_CONNECTING: return "CONNECTING";
    case WIFI_ONLINE:     return "ONLINE";
    default:              return "OFFLINE";
  }
}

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

// Whole screen, called every 500 ms in every state
void drawScreen() {
  bool isOnline = (wifiState == WIFI_ONLINE);
  int bars = 0;                      // no signal shown unless online
  if (isOnline) bars = rssiToBars(WiFi.RSSI());

  display.clearDisplay();            // wipe the old frame
  display.setTextSize(1);            // 6 x 8 px per character

  display.setCursor(0, 0);           // line 1 (yellow area): network name + bars
  display.print(WIFI_SSID);
  drawBars(bars);

  display.setCursor(0, 20);          // line 2: state
  display.print(stateText());

  if (isOnline) {
    display.setCursor(0, 32);        // line 3: IP
    display.print(WiFi.localIP());
    display.setCursor(0, 44);        // line 4: signal in dBm
    display.printf("%d dBm", WiFi.RSSI());

    unsigned long upSeconds = (millis() - stateStartMs) / 1000;  // time ONLINE
    int minutes = upSeconds / 60;
    int seconds = upSeconds % 60;
    display.setCursor(0, 56);        // line 5: "up 03:25"
    display.printf("up %02d:%02d", minutes, seconds);
  }

  display.display();                 // push the frame to the screen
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

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("\nOLED not found");
    while (true) {}
  }
  display.setTextColor(SSD1306_WHITE);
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

  // OLED every 500 ms, in every state
  if (now - lastDrawMs >= DRAW_INTERVAL_MS) {
    lastDrawMs = now;
    drawScreen();
  }
}
