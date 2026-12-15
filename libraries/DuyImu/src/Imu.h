// Imu.h: MPU6050/6500 over I2C, no library.

#pragma once
#include <Arduino.h>

struct ImuData {
  float ax, ay, az;  // g, accel offset already removed
  float gx, gy, gz;  // deg/s, gyro offset already removed
};

// Check WHO_AM_I (0x68 or 0x70), wake up, gyro +-2000 dps.
// Returns false if no IMU answers at this address. Call Wire.begin() first.
bool imuBegin(int address = 0x68);

// Accel offsets in g for THIS board (printed once by runAccelCalibration). Default 0.
void imuSetAccelOffset(float xOffset, float yOffset, float zOffset);

// Average 200 gyro samples (~1 s, board must be still), keep them as gyro offsets.
void calibrateGyro();

// Read 14 bytes, fill *data in g and deg/s. Returns false if bytes are missing.
bool readImu(ImuData* data);

// One-call helper (uses Serial): asks to place the board flat, waits 3 s,
// calls calibrateAccel(), prints the 3 offset lines to copy into the sketch.
void runAccelCalibration();

// Board flat and still: average 500 accel reads (~2.5 s), store offsets (expects 0, 0, +1 g).
void calibrateAccel();
