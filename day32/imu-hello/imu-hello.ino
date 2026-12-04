/*
 * imu-hello
 * Read an MPU6050-family IMU (GY-521) over I2C without a library.
 * - On start: read WHO_AM_I (0x68 = MPU6050, 0x70 = MPU6500). Anything else: "IMU not found", stop.
 * - Wake the chip (PWR_MGMT_1 = 0x00) and read it back.
 * - Every 50 ms: read accel (6 bytes from 0x3B, 16384 = 1 g) and gyro (6 bytes from 0x43, 131 = 1 deg/s),
 *   print one line "AX:..,AY:..,AZ:..,GX:..,GY:..,GZ:.." (works in Serial Monitor and Serial Plotter).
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
const unsigned long READ_INTERVAL_MS = 50;

unsigned long lastRead = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  byte id = readRegister(REG_WHO_AM_I);
  Serial.print("WHO_AM_I = 0x");
  Serial.println(id, HEX);
  if (id != ID_MPU6050 && id != ID_MPU6500) {
    Serial.println("IMU not found");
    while (true) {}
  }
  writeRegister(REG_PWR_MGMT_1, 0x00);
  byte power = readRegister(REG_PWR_MGMT_1);
  Serial.print("PWR_MGMT_1 = 0x");
  Serial.println(power, HEX);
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

void readAccel() {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(REG_ACCEL_XOUT_H);
  Wire.endTransmission(false);
  Wire.requestFrom(IMU_ADDR, 6);
  int16_t accelX = readInt16();
  int16_t accelY = readInt16();
  int16_t accelZ = readInt16();
  Serial.print("AX:");
  Serial.print(accelX);
  Serial.print(",AY:");
  Serial.print(accelY);
  Serial.print(",AZ:");
  Serial.print(accelZ);
  Serial.print(",");      // line continues with gyro values
}

void readGyro() {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(REG_GYRO_XOUT_H);
  Wire.endTransmission(false);
  Wire.requestFrom(IMU_ADDR, 6);
  int16_t gyroX = readInt16();
  int16_t gyroY = readInt16();
  int16_t gyroZ = readInt16();
  Serial.print("GX:");
  Serial.print(gyroX);
  Serial.print(",GY:");
  Serial.print(gyroY);
  Serial.print(",GZ:");
  Serial.println(gyroZ);  // end of line = one sample for the plotter
}

void loop() {
  unsigned long now = millis();
  if (now - lastRead >= READ_INTERVAL_MS) {
    lastRead = now;
    readAccel();
    readGyro();
  }
}
