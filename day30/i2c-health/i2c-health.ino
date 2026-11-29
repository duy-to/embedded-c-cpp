#include <Wire.h>

struct Device {
  String name;
  byte address;
  bool wasPresent;
};

Device devices[] = { { "OLED", 0x3C, false },
                     { "IMU", 0x68, false } };

unsigned long checkInterval = 2000;
unsigned long lastCheck = 0;

const int ledPin = 18;

int devicesCount = sizeof(devices) / sizeof(devices[0]);

void setup() {
  Wire.begin(21, 22);
  Serial.begin(115200);
  for (int i = 0; i < devicesCount; i++) {
    devices[i].wasPresent = isAnswering(devices[i].address);  // first look
    printStatus(&devices[i]);
  }
  pinMode(ledPin, OUTPUT);
}

String readCommand() {
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toLowerCase();
    return command;
  }
  return "";
}

bool isAnswering(byte address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void printStatus(Device* device) {
  Serial.print(device->name);
  Serial.print(" 0x");
  Serial.print(device->address, HEX);
  if (device->wasPresent) {
    Serial.println(": OK");
  } else {
    Serial.println(": MISSING");
  }
}

bool checkDevice(Device* device) {
  bool isPresent = isAnswering(device->address);
  if (device->wasPresent && !isPresent) {
    Serial.print(device->name);
    Serial.println(": LOST");
  } else if (!device->wasPresent && isPresent) {
    Serial.print(device->name);
    Serial.println(": FOUND");
  }
  device->wasPresent = isPresent;
  return isPresent;
}

void loop() {
  String command = readCommand();
  unsigned long now = millis();
  bool isAnyMissing = false;

  if (now - lastCheck >= checkInterval) {
    lastCheck = now;
    for (int i = 0; i < devicesCount; i++) {
      bool isPresent = checkDevice(&devices[i]);
      if (!isPresent) {
        isAnyMissing = true;
      }
    }
    digitalWrite(ledPin, isAnyMissing);
  }

  if (command == "status") {
    for (int i = 0; i < devicesCount; i++) {
      printStatus(&devices[i]);
    }
  } else if (command.length() > 0) {
    Serial.print("Unknown command: ");
    Serial.println(command);
  }
}
