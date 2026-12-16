#include "esp_system.h"

const unsigned long LED_ON_INTERVAL_MS = 3000;

const int RED_LED_PIN = 18;
const int YELLOW_LED_PIN = 16;
const int GREEN_LED_PIN = 17;
const int WHITE_LED_PIN = 13;

const int MOTOR_PIN = 32;

const int ledPins[] = { RED_LED_PIN, YELLOW_LED_PIN, GREEN_LED_PIN, WHITE_LED_PIN };
const int ledCount = sizeof(ledPins) / sizeof(ledPins[0]);

int motorDuty = 0;

unsigned long reasonLedOnMs = 0;
bool isReasonLedOn = false;

const char* resetReasonText(esp_reset_reason_t code) {
  switch (code) {
    case ESP_RST_BROWNOUT: return "[RESET][ERROR] Brownout detected! Voltage dropped below threshold (check power supply/wiring)";
    case ESP_RST_SW: return "[RESET][INFO] Software reset triggered (ESP.restart or firmware/config restart)";
    case ESP_RST_POWERON: return "[RESET][INFO] Power-on reset (cold boot)";
    case ESP_RST_PANIC: return "[RESET][ERROR] CPU panic/exception detected";
    case ESP_RST_EXT: return "[RESET][INFO] External reset pin";
    case ESP_RST_TASK_WDT: return "[RESET][ERROR] Task watchdog: code stuck too long";
    case ESP_RST_INT_WDT: return "[RESET][ERROR] Interrupt watchdog: stuck in interrupt";
    case ESP_RST_DEEPSLEEP: return "[RESET][INFO] Woke up from deep sleep";
    default: return "[RESET][WARN] Unknown reset reason";
  }
}

void turnOffAllLeds() {
  for (int i = 0; i < ledCount; i++) {
    digitalWrite(ledPins[i], LOW);
  }
}

void showReasonLed(esp_reset_reason_t reason) {
  turnOffAllLeds();
  switch (reason) {
    case ESP_RST_BROWNOUT:
    case ESP_RST_PANIC:
      digitalWrite(RED_LED_PIN, HIGH);
      break;
    case ESP_RST_SW:
      digitalWrite(YELLOW_LED_PIN, HIGH);
      break;
    case ESP_RST_POWERON:
      digitalWrite(GREEN_LED_PIN, HIGH);
      break;
    default:
      digitalWrite(WHITE_LED_PIN, HIGH);
      break;
  }
}

void showResetReason() {
  esp_reset_reason_t why = esp_reset_reason();
  Serial.printf("[boot] reason code %d\n", why);
  Serial.println(resetReasonText(why));

  showReasonLed(why);
  reasonLedOnMs = millis();
  isReasonLedOn = true;
}

bool isNumber(String text) {
  if (text.length() == 0) {
    return false;
  }
  for (int i = 0; i < text.length(); i++) {
    if (!isDigit(text[i])) {
      return false;
    }
  }
  return true;
}

void readCommand() {
  if (Serial.available() == 0) return;

  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toLowerCase();
  if (command.length() == 0) return;

  if (command == "s") {
    setMotorPercent(0);
    Serial.println("[motor] stop");
    return;
  }
  if (!isNumber(command)) {
    Serial.println("[cmd] 0..100 only");
    return;
  }
  int percentSpeed = command.toInt();
  if (percentSpeed > 100) {
    Serial.println("[cmd] 0..100 only");
    return;
  }
  setMotorPercent(percentSpeed);
  Serial.printf("[motor] %d%% (duty %d)\n", percentSpeed, motorDuty);
}

void setMotorPercent(int percent) {
  motorDuty = map(percent, 0, 100, 0, 255);
  analogWrite(MOTOR_PIN, motorDuty);
}

void setup() {
  for (int i = 0; i < ledCount; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  pinMode(MOTOR_PIN, OUTPUT);
  Serial.begin(115200);
  showResetReason();
  Serial.println("Ready! Enter motor speed (0-100)% ");
}

void loop() {
  if (isReasonLedOn && (millis() - reasonLedOnMs >= LED_ON_INTERVAL_MS)) {
    turnOffAllLeds();
    isReasonLedOn = false;
  }
  readCommand();
}
