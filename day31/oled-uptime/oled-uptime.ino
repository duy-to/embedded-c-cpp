#include <Wire.h>
#include <Adafruit_SSD1306.h>

const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// For drawing the screen
const unsigned long DRAW_INTERVAL_MS = 1000;
unsigned long lastDraw = 0;

// For checking devices
const unsigned long CHECK_INTERVAL_MS = 2000;
unsigned long lastCheck = 0;

struct Device {
  String name;
  const byte address;
  bool wasPresent;
};

Device devices[] = {
  { "OLED", 0x3C, false },
};

int deviceCount = sizeof(devices) / sizeof(devices[0]);

bool isAnswering(byte address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void checkDevice(Device* device) {
  bool isPresent = isAnswering(device->address);
  if (!isPresent && device->wasPresent) {
    Serial.print(device->name);
    Serial.println(" not found!");
    while (true) {}
  }
}

void drawScreen(unsigned long uptimeMs) {
  int barWidth = 0;
  int second = uptimeMs / 1000;
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print("Day 31");
  display.setCursor(0, 30);
  display.setTextSize(1);
  display.print("Uptime: ");
  if (second >= 60) {
    display.print(second / 60);
    display.print(" minute(s) ");
    display.print(second % 60);
    display.println(" s");
  } else {
    display.print(second);
    display.println(" s ");
  }
  display.drawRect(0, 54, 120, 8, SSD1306_WHITE);
  barWidth = (second % 60) * 2;
  display.fillRect(0, 54, barWidth, 8, SSD1306_WHITE);
  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  for (int i = 0; i < deviceCount; i++) {
    devices[i].wasPresent = isAnswering(devices[i].address);
    if (devices[i].wasPresent == false) {
      Serial.print(devices[i].name);
      Serial.println(" not found!");
      while (true) {}
    }
  }
  Serial.println("OLED uptime");
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  unsigned long now = millis();
  if (now - lastDraw >= DRAW_INTERVAL_MS) {
    lastDraw = now;
    drawScreen(now);
  }
  if (now - lastCheck >= CHECK_INTERVAL_MS) {
    lastCheck = now;
    for (int i = 0; i < deviceCount; i++) {
      checkDevice(&devices[i]);
    }
  }
}
