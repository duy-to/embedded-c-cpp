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
  uint32_t pinMv = analogReadMilliVolts(VIN_SENSE_PIN);
  return pinMv;
}

int readBatteryMv() {
  uint32_t sum = 0;
  for (int i = 0; i < AVERAGE_SAMPLES; i++) {
    sum += readOnceMv();
  }
  int averageMv = (sum / AVERAGE_SAMPLES) * DIVIDER_RATIO;
  return averageMv;
}

int percentFromMv(const BatteryPoint* batteryCurvePtr, int averageMv) {
  // clamp only the copy used for the lookup, limits come from the table itself
  averageMv = constrain(averageMv, batteryCurvePtr[0].mv, batteryCurvePtr[pointCount - 1].mv);
  for (int i = 0; i < pointCount - 1; i++) {
    BatteryPoint low = batteryCurvePtr[i];
    BatteryPoint high = batteryCurvePtr[i + 1];
    if (averageMv <= high.mv) {
      // multiply first, divide last: int maths stays correct
      return low.percentBat + (averageMv - low.mv) * (high.percentBat - low.percentBat) / (high.mv - low.mv);
    }
  }
  return 100;  // never reached after constrain, keeps the compiler happy
}

void printPercentFromMv(int percent, int averageMv) {
  Serial.printf("[bat] %.3f V %d %%\n", averageMv / 1000.0, percent);
}

void setup() {
  Serial.begin(115200);
}

void loop() {
  unsigned long now = millis();
  if (now - lastPrintMs >= PRINT_BATTERY_INTERVAL_MS) {
    lastPrintMs = now;
    int mVBat = readBatteryMv();
    int percent = percentFromMv(batteryCurve, mVBat);
    printPercentFromMv(percent, mVBat);
  }
}
