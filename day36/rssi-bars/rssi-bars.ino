// Warm-up: turn WiFi RSSI (dBm) into phone-style bars 0-4, written two ways.
#include <WiFi.h>

int rssi[] = { -90, -80, -65, -70, -40, -55 };

// Way 1: if-ladder, strongest first, >=
int rssiToBars1(int rssi) {
  if (rssi >= -50) {
    return 4;
  } else if (rssi >= -60) {
    return 3;
  } else if (rssi >= -70) {
    return 2;
  } else if (rssi >= -80) {
    return 1;
  } else return 0;
}

// Way 2: map -90..-50 dBm onto 0..4 bars, then clamp
int rssiToBars2(int rssi) {
  int bars = map(rssi, -90, -50, 0, 4);
  bars = constrain(bars, 0, 4);
  return bars;
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 6; i++) {
    int bars = rssiToBars1(rssi[i]);
    Serial.println(bars);
  }
}

void loop() {
}
