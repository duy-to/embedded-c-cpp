struct BatteryPoint {
  int mv;
  int percentBat;
};

const BatteryPoint batteryCurve[] = {
  { 3300, 0 },
  { 3600, 5 },
  { 3700, 15 },
  { 3750, 25 },
  { 3800, 40 },
  { 3850, 55 },
  { 3950, 70 },
  { 4050, 85 },
  { 4200, 100 },
};

unsigned long lastPrintMs = 0;
const unsigned long PRINT_BATTERY_INTERVAL_MS = 500;

const int pointCount = sizeof(batteryCurve) / sizeof(batteryCurve[0]);
const int AVERAGE_SAMPLES = 16;

const int VIN_SENSE_PIN = 35;  // middle of the 10k + 10k divider on VIN
const int DIVIDER_RATIO = 2;   // two equal resistors: pin sees VIN / 2

uint32_t readOnceMv() {
  uint32_t vinMv = analogReadMilliVolts(VIN_SENSE_PIN) * DIVIDER_RATIO;
  return vinMv;
}

int readBatteryMv() {
  uint32_t sum = 0;
  for (int i = 0; i < AVERAGE_SAMPLES; i++) {
    sum += readOnceMv();
  }
  int averageMv = sum / AVERAGE_SAMPLES;
  return averageMv;
}

int percentFromMv(const BatteryPoint* batteryCurvePtr, int averageMv) {
  int percent = 0;
  averageMv = constrain(averageMv, 3300, 4200);
  for (int i = 0; i < pointCount - 1; i++) {
    int lowerV = batteryCurvePtr[i].mv;
    int higherV = batteryCurvePtr[i + 1].mv;
    int lowerPercent = batteryCurvePtr[i].percentBat;
    int higherPercent = batteryCurvePtr[i + 1].percentBat;
    if (averageMv >= lowerV && averageMv <= higherV) {
      percent = (((averageMv - lowerV) / (float)(higherV - lowerV)) * (higherPercent - lowerPercent)) + lowerPercent;
    }
  }
  return percent;
}

void printPercentFromMv(int percent, int averageMv) {
  Serial.printf("[bat] %.3f V %d %%\n", averageMv / 1000.0, percent);
}

void setup() {
  Serial.begin(115200);
}

void loop() {
  if (millis() - lastPrintMs >= PRINT_BATTERY_INTERVAL_MS) {
    int mVBat = readBatteryMv();
    int percent = percentFromMv(batteryCurve, mVBat);
    printPercentFromMv(percent, mVBat);
    lastPrintMs = millis();
  }
}
