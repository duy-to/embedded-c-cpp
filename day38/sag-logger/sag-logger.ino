#include "esp_system.h"

const unsigned long LED_ON_INTERVAL_MS = 3000;
const unsigned long SAMPLE_INTERVAL_US = 500;   // one sample every 0.5 ms
const float US_PER_MS = 1000.0;

const int RED_LED_PIN = 18;
const int YELLOW_LED_PIN = 16;
const int GREEN_LED_PIN = 17;
const int WHITE_LED_PIN = 13;

const int MOTOR_PIN = 32;
const int VIN_SENSE_PIN = 35;      // middle of the 10k + 10k divider on VIN
const int DIVIDER_RATIO = 2;       // two equal resistors: pin sees VIN / 2

const int SAMPLES = 400;           // 400 x 0.5 ms = 200 ms
const int MOTOR_START_SAMPLE = 40; // motor starts after 20 ms
const int RAMP_SAMPLES = 300;      // soft start: 0 -> 100 % in 150 ms

const int ledPins[] = { RED_LED_PIN, YELLOW_LED_PIN, GREEN_LED_PIN, WHITE_LED_PIN };
const int ledCount = sizeof(ledPins) / sizeof(ledPins[0]);

int motorDuty = 0;
unsigned long reasonLedOnMs = 0;
bool isReasonLedOn = false;

// capture state: readCommand starts it, loop does it
uint32_t vinSamples[SAMPLES];      // mV of VIN
int samplesCount = sizeof(vinSamples) / sizeof(vinSamples[0]);
int sampleIndex = 0;               // next empty slot
bool isCapturing = false;
bool isSoftStart = false;
unsigned long lastSampleUs = 0;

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

void setMotorPercent(int percent) {
  motorDuty = map(percent, 0, 100, 0, 255);
  analogWrite(MOTOR_PIN, motorDuty);
}

void startCapture(bool soft) {
  isSoftStart = soft;
  sampleIndex = 0;
  isCapturing = true;
  lastSampleUs = micros();
  Serial.println(soft ? "[cmd] soft start, capturing..." : "[cmd] hard start, capturing...");
}

void readCommand() {
  if (Serial.available() == 0) return;

  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toLowerCase();
  if (command.length() == 0) return;
  if (isCapturing) return;         // busy: ignore commands while capturing

  if (command == "h") {
    startCapture(false);
  } else if (command == "s") {
    startCapture(true);
  } else {
    Serial.println("[cmd] h = hard start, s = soft start");
  }
}

// Motor speed for the current sample: 3 cases
void updateMotorForSample() {
  int elapsedSamples = sampleIndex - MOTOR_START_SAMPLE;  // steps since sample 40
  int percent = 0;                                        // default: off
  if (elapsedSamples >= 0) {
    percent = 100;
  }
  if (isSoftStart && elapsedSamples >= 0 && elapsedSamples < RAMP_SAMPLES) {
    percent = elapsedSamples * 100 / RAMP_SAMPLES;
  }
  setMotorPercent(percent);
}

// Print every sample (one per line, for Serial Plotter), then the summary LAST
// so it stays visible at the bottom of the Serial Monitor.
void printSagReport() {
  int lowest = vinSamples[0];
  int lowestSample = 0;
  for (int i = 0; i < samplesCount; i++) {
    if (lowest > vinSamples[i]) {
      lowest = vinSamples[i];
      lowestSample = i;
    }
    Serial.println(vinSamples[i]);
  }
  float lowestAt = (lowestSample * SAMPLE_INTERVAL_US) / US_PER_MS;
  int drop = vinSamples[0] - lowest;
  Serial.printf("[sag] min %d mV at %.2f ms, drop %d mV\n", lowest, lowestAt, drop);
}

void showCurrentVoltage() {
  uint32_t vinMv = analogReadMilliVolts(VIN_SENSE_PIN) * DIVIDER_RATIO;
  Serial.printf("[vin] idle %lu mV\n", vinMv);
}

void setup() {
  for (int i = 0; i < ledCount; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  pinMode(MOTOR_PIN, OUTPUT);
  setMotorPercent(0);
  Serial.begin(115200);
  showResetReason();
  showCurrentVoltage();
  Serial.println("Ready! h = hard start, s = soft start");
}

void loop() {
  if (isReasonLedOn && (millis() - reasonLedOnMs >= LED_ON_INTERVAL_MS)) {
    turnOffAllLeds();
    isReasonLedOn = false;
  }
  readCommand();

  unsigned long nowUs = micros();
  if (isCapturing && nowUs - lastSampleUs >= SAMPLE_INTERVAL_US) {
    lastSampleUs = nowUs;
    vinSamples[sampleIndex] = analogReadMilliVolts(VIN_SENSE_PIN) * DIVIDER_RATIO;
    updateMotorForSample();
    sampleIndex++;
    if (sampleIndex == SAMPLES) {   // film full: stop motor, then print once
      isCapturing = false;
      setMotorPercent(0);
      printSagReport();
    }
  }
}
