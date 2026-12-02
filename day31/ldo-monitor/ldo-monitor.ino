/*
  LDO monitor (Day 31)
  - A 10k pot on GPIO34 pretends to be a 1S LiPo: ADC 0..4095 -> 3.00..4.20 V.
  - LDO output = battery - 0.20 V dropout (AP2112-3.3), clamped at 3.30 V.
  - Status: >= 3.25 V OK, 3.00..3.25 V DROPOUT, < 3.00 V LOW (ESP32 may reset).
  - Hysteresis (0.03 V) so ADC noise at a threshold does not flip the status:
    OK->DROPOUT < 3.25, DROPOUT->OK >= 3.28, DROPOUT->LOW < 3.00, LOW->DROPOUT >= 3.03.
  - Hardware: 100 uF capacitor GPIO34 -> GND filters ADC noise.
  - OLED (SSD1306, 0x3C) redraws every 200 ms: battery V, LDO out, status, battery bar.
  - Serial prints only when the status changes, e.g. "OK -> DROPOUT at 3.44V".
  - Stops with an error if the OLED does not answer on I2C. No delay().
*/
#include <Wire.h>
#include <Adafruit_SSD1306.h>

const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const unsigned long DRAW_INTERVAL_MS = 200;
unsigned long lastDraw = 0;
const unsigned long CHECK_INTERVAL_MS = 2000;
unsigned long lastCheck = 0;

const int POT_PIN = 34;
const float DROPOUT_V = 0.20;

enum Status { STATUS_OK, STATUS_DROP_OUT, STATUS_LOW };
Status status;
Status lastStatus = STATUS_OK;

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

float readBattery() {
  float rawValue = analogRead(POT_PIN);
  return 3.00 + rawValue * 1.20 / 4095;
}

float calcLdoOutput(float batteryV) {
  float ldoOutV = batteryV - DROPOUT_V;
  if (ldoOutV > 3.30) {
    ldoOutV = 3.30;
  }
  return ldoOutV;
}

void ldoStatus(float ldoOutV, Status* statusPtr) {
  switch (*statusPtr) {
    case STATUS_OK:
      if (ldoOutV < 3.25) {
        *statusPtr = STATUS_DROP_OUT;
      }
      break;
    case STATUS_DROP_OUT:
      if (ldoOutV >= 3.28) {
        *statusPtr = STATUS_OK;
      } else if (ldoOutV < 3.00) {
        *statusPtr = STATUS_LOW;
      }
      break;
    case STATUS_LOW:
      if (ldoOutV >= 3.03) {
        *statusPtr = STATUS_DROP_OUT;
      }
      break;
  }
}

String statusText(Status s) {
  switch (s) {
    case STATUS_OK:       return "OK";
    case STATUS_DROP_OUT: return "DROPOUT";
    case STATUS_LOW:      return "LOW";
  }
  return "?";
}

void printStatusChange(float batteryV) {
  if (status != lastStatus) {
    Serial.print(statusText(lastStatus));
    Serial.print(" -> ");
    Serial.print(statusText(status));
    Serial.print(" at ");
    Serial.print(batteryV, 2);
    Serial.println("V");
    lastStatus = status;
  }
}

void drawBatteryVoltage(float batteryV, float ldoOutV, Status* statusPtr) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(batteryV, 2);
  display.print(" V");
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.print("LDO out: ");
  display.print(ldoOutV);
  display.print(" V");
  display.setCursor(0, 30);
  display.print("Status: ");
  display.print(statusText(*statusPtr));
  display.drawRect(0, 54, 120, 8, SSD1306_WHITE);
  int barWidth = ((batteryV - 3.00) / 1.20) * 120;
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
  Serial.println("LDO monitor");
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  unsigned long now = millis();

  // 1. Measure + decide (every loop)
  float batteryV = readBattery();
  float ldoOutV = calcLdoOutput(batteryV);
  ldoStatus(ldoOutV, &status);

  // 2. Event: status changed -> print once
  printStatusChange(batteryV);

  // 3. Event: 200 ms passed -> redraw
  if (now - lastDraw >= DRAW_INTERVAL_MS) {
    lastDraw = now;
    drawBatteryVoltage(batteryV, ldoOutV, &status);
  }

  // 4. Event: 2 s passed -> check I2C devices
  if (now - lastCheck >= CHECK_INTERVAL_MS) {
    lastCheck = now;
    for (int i = 0; i < deviceCount; i++) {
      checkDevice(&devices[i]);
    }
  }
}
