/*
 * accel-calibrate (Day 33, M1)
 * One-time accelerometer offset calibration for MPU6050/6500 over I2C, no library.
 * Startup: WHO_AM_I check, wake, gyro +-2000 dps, gyro calibration (keep still).
 * Then: "Place board FLAT (chip up)", wait 3 s, average 500 accel reads (~2.5 s).
 *   Offset X, Y = average (should be 0 g); offset Z = average - 1.0 (flat should be +1 g).
 *   Face-up because the drone flies upright; needs a flat hard surface (tilt changes X/Y).
 * Prints 3 lines "const float ACCEL_?_OFFSET = ...;" to copy into tilt-angle (M2).
 * Loop: every 500 ms prints accel minus offset in g -> flat ~ 0 0 +1.
 *   "IMU read error" if a read misses bytes.
 * Read errors during calibration are not checked (setup only).
 * Wiring: SDA GPIO21, SCL GPIO22, VCC 3V3, AD0 open (0x68).
 *
 * Result 2026-12-06 (2 matching runs): X -0.0304, Y 0.0227, Z 0.0667 g
 */
#include <Wire.h>

const int IMU_ADDR = 0x68;
const int REG_WHO_AM_I = 0x75;
const int REG_PWR_MGMT_1 = 0x6B;
const int REG_GYRO_CONFIG = 0x1B;   // REG_ = locker number
const int REG_ACCEL_XOUT_H = 0x3B;  // 0x3B..0x48: AX AY AZ TEMP GX GY GZ, H before L
const int REG_GYRO_XOUT_H = 0x43;
const int ID_MPU6050 = 0x68;
const int ID_MPU6500 = 0x70;
const int GYRO_FS_2000 = 3;  // value for GYRO_CONFIG bits 4-3

const float ACCEL_SCALE = 16384.0;  // counts per g (+-2 g)
const float GYRO_SCALE = 16.4;      // counts per deg/s (+-2000)
const int GYRO_CALIBRATION_SAMPLES = 200;
const float ACCEL_CALIBRATION_SAMPLES = 500.0;  // float so the average is not integer division
const unsigned long READ_INTERVAL_MS = 500;
const unsigned long PLACE_BOARD_DELAY_MS = 3000;

unsigned long lastRead = 0;
int16_t gyroXOffset = 0;  // measured at start, so variables, not const
int16_t gyroYOffset = 0;
int16_t gyroZOffset = 0;
float accelXOffset = 0;   // g, measured in calibrateAccel()
float accelYOffset = 0;
float accelZOffset = 0;

struct ImuData {
  float ax, ay, az;  // g
  float gx, gy, gz;  // deg/s
};

// --- I2C helpers ---
bool startRead(byte reg, int count) {  // point at reg, ask for count bytes
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  return Wire.requestFrom(IMU_ADDR, count) == count;
}

byte readRegister(byte reg) {
  startRead(reg, 1);
  return Wire.read();  // 0xFF if nothing came
}

void writeRegister(byte reg, byte value) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

int16_t readInt16() {
  byte high = Wire.read();
  byte low = Wire.read();
  return (int16_t)((high << 8) | low);
}

// --- IMU ---
void calibrateAccel() {  // board flat, chip up: expected 0, 0, +1 g
  int32_t sumX = 0, sumY = 0, sumZ = 0;
  for (int i = 0; i < ACCEL_CALIBRATION_SAMPLES; i++) {
    startRead(REG_ACCEL_XOUT_H, 6);
    sumX += readInt16();
    sumY += readInt16();
    sumZ += readInt16();
    delay(5);
  }
  float accelXAvg = sumX / ACCEL_CALIBRATION_SAMPLES;
  accelXOffset = accelXAvg / ACCEL_SCALE;
  float accelYAvg = sumY / ACCEL_CALIBRATION_SAMPLES;
  accelYOffset = accelYAvg / ACCEL_SCALE;
  float accelZAvg = sumZ / ACCEL_CALIBRATION_SAMPLES;
  accelZOffset = (accelZAvg / ACCEL_SCALE) - 1.0;  // reading - (+1 g)
}

void calibrateGyro() {  // writes the globals directly
  int32_t sumX = 0, sumY = 0, sumZ = 0;
  for (int i = 0; i < GYRO_CALIBRATION_SAMPLES; i++) {
    startRead(REG_GYRO_XOUT_H, 6);
    sumX += readInt16();
    sumY += readInt16();
    sumZ += readInt16();
    delay(5);  // spread samples over ~1 s (setup only)
  }
  gyroXOffset = sumX / GYRO_CALIBRATION_SAMPLES;
  gyroYOffset = sumY / GYRO_CALIBRATION_SAMPLES;
  gyroZOffset = sumZ / GYRO_CALIBRATION_SAMPLES;
}

bool readImu(ImuData* data) {
  if (!startRead(REG_ACCEL_XOUT_H, 14)) {
    return false;
  }
  int16_t accelX = readInt16();
  int16_t accelY = readInt16();
  int16_t accelZ = readInt16();
  readInt16();  // skip temperature
  int16_t gyroX = readInt16();
  int16_t gyroY = readInt16();
  int16_t gyroZ = readInt16();
  data->ax = accelX / ACCEL_SCALE;
  data->ay = accelY / ACCEL_SCALE;
  data->az = accelZ / ACCEL_SCALE;
  data->gx = (gyroX - gyroXOffset) / GYRO_SCALE;  // subtract offset first, then divide
  data->gy = (gyroY - gyroYOffset) / GYRO_SCALE;
  data->gz = (gyroZ - gyroZOffset) / GYRO_SCALE;
  return true;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  byte id = readRegister(REG_WHO_AM_I);
  Serial.printf("WHO_AM_I = 0x%X\n", id);
  if (id != ID_MPU6050 && id != ID_MPU6500) {
    Serial.println("IMU not found");
    while (true) {}
  }

  writeRegister(REG_PWR_MGMT_1, 0x00);                // wake up
  writeRegister(REG_GYRO_CONFIG, GYRO_FS_2000 << 3);  // +-2000 dps

  Serial.println("Calibrating gyro... keep still");
  calibrateGyro();
  Serial.printf("Gyro offset: %d %d %d\n", gyroXOffset, gyroYOffset, gyroZOffset);

  Serial.println("Place board FLAT (chip up) and keep still...");
  delay(PLACE_BOARD_DELAY_MS);
  calibrateAccel();
  Serial.println("Copy these 3 lines into tilt-angle:");
  Serial.printf("const float ACCEL_X_OFFSET = %.4f;\n", accelXOffset);
  Serial.printf("const float ACCEL_Y_OFFSET = %.4f;\n", accelYOffset);
  Serial.printf("const float ACCEL_Z_OFFSET = %.4f;\n", accelZOffset);
}

void loop() {
  unsigned long now = millis();
  if (now - lastRead >= READ_INTERVAL_MS) {
    lastRead = now;
    ImuData imu;
    if (!readImu(&imu)) {
      Serial.println("IMU read error");
    } else {
      Serial.printf("%.4f %.4f %.4f\n", imu.ax - accelXOffset, imu.ay - accelYOffset, imu.az - accelZOffset);
    }
  }
}
