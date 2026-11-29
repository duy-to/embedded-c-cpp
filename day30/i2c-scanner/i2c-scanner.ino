#include <Wire.h>

void setup() {
  Wire.begin(21, 22);
  Serial.begin(115200);
  Serial.println("I2C scanner. Type 'scan' to scan again.");
  scan();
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

void scan() {
  int count = 0;
  for (int i = 1; i <= 126; i++) {
    Wire.beginTransmission(i);
    byte result = Wire.endTransmission();
    if (result == 0) {
      if (i >= 16) {
        Serial.print("Found: 0x");
        Serial.println(i, HEX);
      } else {
        Serial.print("Found: 0x0");
        Serial.println(i, HEX);
      }
      count++;
    }
  }
  if (count > 0) {
    Serial.print("Done: ");
    Serial.print(count);
    Serial.println(" Device(s)");
  } else {
    Serial.println("No device found. Check wires and pull-ups.");
  }
}

void loop() {
  String command = readCommand();
  if (command == "scan") {
    scan();
  } else if (command.length() > 0) {
    Serial.print("Unknown command: ");
    Serial.println(command);
  }
}
