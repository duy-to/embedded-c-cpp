// Imu.cpp: MPU6050/6500 over I2C, no library (Day 34, from tilt-angle / accel-calibrate Day 33).
#include "Imu.h"
#include <Wire.h>

// --- registers: fixed by the chip, the user never needs them -> static (private) ---
static const int REG_WHO_AM_I = 0x75;
static const int REG_PWR_MGMT_1 = 0x6B;
static const int REG_GYRO_CONFIG = 0x1B;   // REG_ = locker number
static const int REG_ACCEL_XOUT_H = 0x3B;  // 0x3B..0x48: AX AY AZ TEMP GX GY GZ, H before L
static const int REG_GYRO_XOUT_H = 0x43;
static const int ID_MPU6050 = 0x68;
static const int ID_MPU6500 = 0x70;
static const int GYRO_FS_2000 = 3;  // value for GYRO_CONFIG bits 4-3

// --- scales ---
static const float ACCEL_SCALE = 16384.0;  // counts per g (+-2 g)
static const float GYRO_SCALE = 16.4;      // counts per deg/s (+-2000)
static const int GYRO_CALIBRATION_SAMPLES = 200;
static const float ACCEL_CALIBRATION_SAMPLES = 500.0;  // float so the average is not integer division
static const unsigned long PLACE_BOARD_DELAY_MS = 3000;

// --- values the library remembers between calls (private) ---
static int imuAddress = 0x68;  // set by imuBegin()
static float accelXOffset = 0;  // g, set by imuSetAccelOffset() or calibrateAccel()
static float accelYOffset = 0;
static float accelZOffset = 0;
static int16_t gyroXOffset = 0;  // raw, set by calibrateGyro()
static int16_t gyroYOffset = 0;
static int16_t gyroZOffset = 0;

// --- I2C helpers (private) ---
static bool startRead(byte reg, int count) {  // point at reg, ask for count bytes
  Wire.beginTransmission(imuAddress);
  Wire.write(reg);
  Wire.endTransmission(false);
  return Wire.requestFrom(imuAddress, count) == count;
}

static byte readRegister(byte reg) {
  startRead(reg, 1);
  return Wire.read();  // 0xFF if nothing came
}

static void writeRegister(byte reg, byte value) {
  Wire.beginTransmission(imuAddress);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

static int16_t readInt16() {
  byte high = Wire.read();
  byte low = Wire.read();
  return (int16_t)((high << 8) | low);
}

// --- public functions (listed in Imu.h) ---
bool imuBegin(int address) {
  imuAddress = address;
  byte id = readRegister(REG_WHO_AM_I);
  if (id != ID_MPU6050 && id != ID_MPU6500) {
    return false;  // the sketch decides what to do (print, stop...)
  }
  writeRegister(REG_PWR_MGMT_1, 0x00);                // wake up
  writeRegister(REG_GYRO_CONFIG, GYRO_FS_2000 << 3);  // +-2000 dps
  return true;
}

void imuSetAccelOffset(float xOffset, float yOffset, float zOffset) {
  accelXOffset = xOffset;
  accelYOffset = yOffset;
  accelZOffset = zOffset;
}

void calibrateGyro() {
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
  data->ax = (accelX / ACCEL_SCALE) - accelXOffset;  // to g first, then subtract offset (g)
  data->ay = (accelY / ACCEL_SCALE) - accelYOffset;
  data->az = (accelZ / ACCEL_SCALE) - accelZOffset;
  data->gx = (gyroX - gyroXOffset) / GYRO_SCALE;  // offset is raw: subtract first, then divide
  data->gy = (gyroY - gyroYOffset) / GYRO_SCALE;
  data->gz = (gyroZ - gyroZOffset) / GYRO_SCALE;
  return true;
}

void runAccelCalibration() {
  Serial.println("Place board FLAT and keep still...");
  delay(PLACE_BOARD_DELAY_MS);
  calibrateAccel();
  Serial.println("Copy these 3 lines into your sketch, then call imuSetAccelOffset():");
  Serial.printf("const float ACCEL_X_OFFSET = %.4f;\n", accelXOffset);
  Serial.printf("const float ACCEL_Y_OFFSET = %.4f;\n", accelYOffset);
  Serial.printf("const float ACCEL_Z_OFFSET = %.4f;\n", accelZOffset);
}

void calibrateAccel() {  // board lying FLAT: expected 0, 0, +1 g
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
