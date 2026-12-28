#include "button_events.h"
ButtonTracker modeButton;
ButtonTracker testButton;

uint32_t startTimeMs[] = { 1000, 200, 100, 405 };
uint32_t endTimeMs[] = { 2500, 215, 400, 410 };

void setup() {
  Serial.begin(115200);
  pinMode(4, INPUT_PULLUP);
  buttonInit(&modeButton);
  buttonInit(&testButton);
  for (int i = 0; i < 4; i++) {
    Serial.printf("Scenario %d:\n", i);
    buttonInit(&testButton);
    for (uint32_t t = 0; t <= 3000; t++) {
      bool fakeDown = (t >= startTimeMs[i] && t < endTimeMs[i]);
      ButtonEvent k = buttonUpdate(&testButton, fakeDown, t);
      if (k == BUTTON_EVENT_SHORT) {
        Serial.printf("Short @ %lu ms\n", t);
      } else if (k == BUTTON_EVENT_LONG) {
        Serial.printf("Long @ %lu ms\n", t);
      }
    }
  }
}

void loop() {
  uint32_t now = millis();
  ButtonEvent e = buttonUpdate(&modeButton, digitalRead(4) == LOW, now);
  if (e == BUTTON_EVENT_SHORT) {
    Serial.printf("Short @ %lu ms\n", now);
  } else if (e == BUTTON_EVENT_LONG) {
    Serial.printf("Long @ %lu ms\n", now);
  }
}