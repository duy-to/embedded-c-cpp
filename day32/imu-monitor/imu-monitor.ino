/*
 * imu-monitor
 * Read an MPU6050-family IMU (GY-521, here MPU6500) over I2C without a library,
 * calibrate the gyro and print real units.
 * - On start: check WHO_AM_I (0x68 = MPU6050, 0x70 = MPU6500), else "IMU not found" and stop.
 * - Wake the chip (PWR_MGMT_1 = 0x00), set gyro range to +-2000 deg/s (GYRO_CONFIG = 3 << 3).
 * - Gyro calibration: board must be still; average 200 readings (~1 s) per axis = offset.
 * - Every 200 ms: one 14-byte burst read from 0x3B (AX AY AZ TEMP GX GY GZ, high byte first)
 *   = one consistent snapshot, converted to units:
 *     accel g = raw / 16384, gyro deg/s = (raw - offset) / 16.4, temp C = raw / 333.87 + 21
 *   prints "A[g] .. .. .. | G[dps] .. .. .. | Temp ..".
 * - If fewer than 14 bytes arrive (e.g. SDA unplugged): prints "IMU read error".
 * Wiring: SDA GPIO21, SCL GPIO22, VCC 3V3, AD0 open (address 0x68).
 */

#include <Wire.h>

const int IMU_ADDR = 0x68;
const int REG_WHO_AM_I = 0x75;
const int REG_PWR_MGMT_1 = 0x6B;
const int REG_ACCEL_XOUT_H = 0x3B;
const int REG_GYRO_XOUT_H = 0x43;
const int ID_MPU6050 = 0x68;
const int ID_MPU6500 = 0x70;
const int GYRO_CONFIG = 0x1B;
const int GYRO_FS_2000 = 3;
const int GYRO_FS_1000 = 2;
const int GYRO_FS_500 = 1;
const unsigned long READ_INTERVAL_MS = 200;

const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE = 16.4;
const float TEMP_SCALE = 333.87;
const float TEMP_OFFSET = 21.0;

unsigned long lastRead = 0;

int16_t gyroXOffset;
int16_t gyroYOffset;
int16_t gyroZOffset;

struct ImuData {
  float ax;
  float ay;
  float az;
  float temp;
  float gx;
  float gy;
  float gz;
};

void calibrateGyro(int16_t* gXO, int16_t* gYO, int16_t* gZO) {
  int32_t sumX = 0;
  int32_t sumY = 0;
  int32_t sumZ = 0;
  for (int i = 0; i < 200; i++) {
    Wire.beginTransmission(IMU_ADDR);
    Wire.write(REG_GYRO_XOUT_H);
    Wire.endTransmission(false);
    Wire.requestFrom(IMU_ADDR, 6);
    sumX += readInt16();
    sumY += readInt16();
    sumZ += readInt16();
    delay(5);
  }
  *gXO = sumX / 200;
  *gYO = sumY / 200;
  *gZO = sumZ / 200;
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
  writeRegister(REG_PWR_MGMT_1, 0x00);
  byte power = readRegister(REG_PWR_MGMT_1);
  Serial.printf("PWR_MGMT_1 = 0x%X\n", power);
  writeRegister(GYRO_CONFIG, GYRO_FS_2000 << 3);
  Serial.println("Calibrating... keep still");
  calibrateGyro(&gyroXOffset, &gyroYOffset, &gyroZOffset);
  Serial.printf("Gyro offset: %d %d %d\n", gyroXOffset, gyroYOffset, gyroZOffset);
}

byte readRegister(byte reg) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(IMU_ADDR, 1);
  return Wire.read();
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

bool readImu(ImuData* data) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(REG_ACCEL_XOUT_H);
  Wire.endTransmission(false);
  int received = Wire.requestFrom(IMU_ADDR, 14);
  if (received != 14) {
    return false;
  }
  int16_t accelX = readInt16();
  int16_t accelY = readInt16();
  int16_t accelZ = readInt16();
  int16_t temp = readInt16();
  int16_t gyroX = readInt16();
  int16_t gyroY = readInt16();
  int16_t gyroZ = readInt16();
  data->ax = accelX / ACCEL_SCALE;
  data->ay = accelY / ACCEL_SCALE;
  data->az = accelZ / ACCEL_SCALE;
  data->temp = temp / TEMP_SCALE + TEMP_OFFSET;
  data->gx = (gyroX - gyroXOffset) / GYRO_SCALE;
  data->gy = (gyroY - gyroYOffset) / GYRO_SCALE;
  data->gz = (gyroZ - gyroZOffset) / GYRO_SCALE;
  return true;
}

void printImu(ImuData* data) {
  Serial.printf("A[g] %.2f %.2f %.2f | ", data->ax, data->ay, data->az);
  Serial.printf("G[dps] %.2f %.2f %.2f | ", data->gx, data->gy, data->gz);
  Serial.printf("Temp %.2f\n", data->temp);
}

void loop() {
  unsigned long now = millis();
  if (now - lastRead >= READ_INTERVAL_MS) {
    lastRead = now;
    ImuData imu;
    bool received = readImu(&imu);
    if (!received) {
      Serial.println("IMU read error");
    } else {
      printImu(&imu);
    }
  }
}
