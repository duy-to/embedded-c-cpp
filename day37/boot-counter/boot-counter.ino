// boot-counter: counts how many times the board has started, kept in flash (Preferences).
// Hold the button on GPIO4 (to GND) while pressing EN to clear the count.
#include <Preferences.h>

const int RESET_BUTTON_PIN = 4;

const char PREFS_NAMESPACE[] = "boots";  // drawer
const char COUNTER_KEY[] = "counter";    // sheet

Preferences prefs;
void setup() {
  Serial.begin(115200);
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
  prefs.begin(PREFS_NAMESPACE, false);
  if (digitalRead(RESET_BUTTON_PIN) == LOW) {
    prefs.clear();
    Serial.println("[flash] counter cleared");
  }
  int counter = prefs.getInt(COUNTER_KEY, 0);
  counter++;
  bool hasCounter = prefs.isKey(COUNTER_KEY);
  if (!hasCounter) {
    Serial.println("Missing!");
  } else {
    Serial.println("Found!");
  }
  Serial.printf("Boot #%d\n", counter);
  prefs.putInt(COUNTER_KEY, counter);
  prefs.end();
}
void loop() {}
