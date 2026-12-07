// Attitude.h: roll/pitch from ImuData with a complementary filter.
// Duy's angle code from tilt-angle (Day 33), split into a library with Claude (Day 34).
#pragma once
#include "Imu.h"  // needs ImuData

struct Attitude {
  float roll;      // deg, filtered (use this)
  float pitch;     // deg, filtered (use this)
  float accRoll;   // deg, from accel only (noisy, for plotting)
  float accPitch;
  float gyroRoll;  // deg, gyro X only added up (drifts, for comparison)
  bool isFirstRead;
};

// Set everything to 0 and mark the next update as the first read.
void resetAttitude(Attitude* att);

// One filter step. dt in seconds since the last call.
void updateAttitude(Attitude* att, const ImuData* data, float dt);
