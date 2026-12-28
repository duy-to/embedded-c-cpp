#include "button_events.h"

ButtonTracker button;

const int RED_LED_PIN = 18;
const int GREEN_LED_PIN = 16;
const int YELLOW_LED_PIN = 17;
const int BUTTON_PIN = 4;

int colorIndex = 0;

bool isAwake = true;

const int ledPins[] = { RED_LED_PIN, YELLOW_LED_PIN, GREEN_LED_PIN };
int ledCount = sizeof(ledPins) / sizeof(ledPins[0]);

void showLed() {
  for (int i = 0; i < ledCount; i++) {
    digitalWrite(ledPins[i], i == colorIndex);
  }
}

const char* colorName() {
  if (colorIndex == 0) return "red";
  if (colorIndex == 1) return "yellow";
  if (colorIndex == 2) return "green";
  return "?";
}

void setup() {
  Serial.begin(115200);
  buttonInit(&button);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  for (int i = 0; i < ledCount; i++) { pinMode(ledPins[i], OUTPUT); }
  Serial.println("Ready!");
  colorIndex = 0;
  showLed();
}

void loop() {
  uint32_t nowMs = millis();
  ButtonEvent event = buttonUpdate(&button, digitalRead(BUTTON_PIN) == LOW, nowMs);
  if (!isAwake) {
    if (event == BUTTON_EVENT_SHORT) {
      Serial.println("ON!");
      colorIndex = 0;
      showLed();
      isAwake = true;
    }
    if (event == BUTTON_EVENT_LONG) {
      Serial.println("[btn] long (already asleep)");
    }
  } else {
    if (event == BUTTON_EVENT_SHORT) {
      colorIndex = (colorIndex + 1) % ledCount;
      Serial.printf("[btn] short @ %lu ms -> %s\n", nowMs, colorName());
      showLed();
    } else if (event == BUTTON_EVENT_LONG) {
      for (int i = 0; i < ledCount; i++) {
        digitalWrite(ledPins[i], LOW);
      }
      isAwake = false;
      Serial.println("[btn] long -> sleep");
    }
  }
}
