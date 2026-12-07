/*
 * imu-library (Day 34): tilt alarm on my Imu + Attitude library
 * tilt-alarm (Day 33) on my own libraries: chip code in Imu.h/.cpp,
 * angle maths (complementary filter) in Attitude.h/.cpp, the alarm stays in this sketch.
 * Startup: "IMU not found" and stop if no IMU at 0x68. Gyro calibration ~1 s, keep still.
 * Every 10 ms: read IMU, update roll/pitch, check tilt state:
 *   LEVEL  -> TILTED when |roll| > 45 OR  |pitch| > 45
 *   TILTED -> LEVEL  when |roll| < 40 AND |pitch| < 40
 *   While TILTED: red LED + buzzer blink every 200 ms.
 * Every 100 ms: Serial Plotter line (commented out so only state changes show).
 * Wiring: SDA GPIO21, SCL GPIO22, VCC 3V3, AD0 open (0x68), red LED GPIO18 (220 ohm), buzzer GPIO19.
 */
#include <Wire.h>
#include "Attitude.h"  // also brings in Imu.h

// --- pins ---
const int ledPin = 18;
const int buzzerPin = 19;

// --- accel offsets of THIS board, in g (printed once by runAccelCalibration) ---
const float ACCEL_X_OFFSET = -0.0304;
const float ACCEL_Y_OFFSET = 0.0227;
const float ACCEL_Z_OFFSET = 0.0667;

// --- timing ---
const float MICROSECOND_TO_SECOND = 1000000.0;
const unsigned long FILTER_INTERVAL_MS = 10;
const unsigned long PRINT_INTERVAL_MS = 100;
const unsigned long LED_BLINKS_INTERVAL = 200;
unsigned long lastRead = 0;
unsigned long lastFilterUs = 0;
unsigned long lastPrinted = 0;
unsigned long lastBlinked = 0;

// --- angles (deg), written only by updateAngles() ---
Attitude att;

// --- alarm ---
bool isOn = false;
enum State { STATE_LEVEL, STATE_TILTED };
State state = STATE_LEVEL;

void printAngles() {  // Serial Plotter format label:value, comma separated
  Serial.printf("roll:%.2f,pitch:%.2f\n", att.roll, att.pitch);
}

void updateTiltState(unsigned long now) {
  if (state == STATE_LEVEL && (fabs(att.pitch) > 45 || fabs(att.roll) > 45)) {
    state = STATE_TILTED;
    Serial.printf("LEVEL -> TILTED at roll %.2f pitch %.2f\n", att.roll, att.pitch);
  } else if (state == STATE_TILTED && (fabs(att.roll) < 40 && fabs(att.pitch) < 40)) {
    state = STATE_LEVEL;
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
    Serial.printf("TILTED -> LEVEL  at roll %.2f pitch %.2f\n", att.roll, att.pitch);
  }
  if (state == STATE_TILTED && (now - lastBlinked >= LED_BLINKS_INTERVAL)) {
    lastBlinked = now;
    isOn = !isOn;
    digitalWrite(ledPin, isOn);
    if (isOn) {
      tone(buzzerPin, 1000, 200);
    } else {
      noTone(buzzerPin);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);

  if (!imuBegin()) {  // default address 0x68
    Serial.println("IMU not found");
    while (true) {}
  }
  imuSetAccelOffset(ACCEL_X_OFFSET, ACCEL_Y_OFFSET, ACCEL_Z_OFFSET);

  Serial.println("Calibrating gyro... keep still");
  calibrateGyro();
  resetAttitude(&att);      // first updateAngles starts from the accel angle
  lastFilterUs = micros();  // so the first dt is ~10 ms, not the whole setup time
}

void loop() {
  unsigned long now = millis();

  // every 10 ms: read, dt, update angles, check tilt
  if (now - lastRead >= FILTER_INTERVAL_MS) {
    lastRead = now;
    ImuData imu;
    if (!readImu(&imu)) {
      Serial.println("IMU read error");
    } else {
      unsigned long nowUs = micros();
      float dt = (nowUs - lastFilterUs) / MICROSECOND_TO_SECOND;
      lastFilterUs = nowUs;
      updateAngles(&att, &imu, dt);
      updateTiltState(now);
    }
  }

  // every 100 ms: one Plotter line
  if (now - lastPrinted >= PRINT_INTERVAL_MS) {
    lastPrinted = now;
    // printAngles();
  }
}
