// Imu.h: MPU6050/6500 over I2C, no library.
// API written by Claude (Day 34); the code inside Imu.cpp is Duy's from Day 32-33.
#pragma once
#include <Arduino.h>

struct ImuData {
  float ax, ay, az;  // g, accel offset already removed
  float gx, gy, gz;  // deg/s, gyro offset already removed
};

// Check WHO_AM_I (0x68 or 0x70), wake up, gyro +-2000 dps.
// Returns false if no IMU answers at this address. Call Wire.begin() first.
bool imuBegin(int address = 0x68);  // default 0x68 (AD0 open); 0x69 if AD0 -> 3V3

// Run ONCE per board, board lying flat and still (~2.5 s). Fills the 3 offsets (g)
// through the pointers; write them down and pass them to imuSetAccelOffset() from then on.
void imuMeasureAccelOffset(float* xOffset, float* yOffset, float* zOffset);

// Accel offsets in g for THIS board (from imuMeasureAccelOffset). Default 0.
void imuSetAccelOffset(float xOffset, float yOffset, float zOffset);

// Average 200 gyro samples (~1 s, board must be still), keep them as gyro offsets.
void calibrateGyro();

// Read 14 bytes, fill *data in g and deg/s. Returns false if bytes are missing.
bool readImu(ImuData* data);
