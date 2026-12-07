// Attitude.h: roll/pitch from ImuData with a complementary filter.
#pragma once
#include <Arduino.h>
#include "Imu.h"   // needs struct ImuData

struct Attitude {
  float roll;        // deg
  float pitch;       // deg
  bool isFirstRead;  // true -> next update starts from the accel angle
};

void resetAttitude(Attitude* att);  // call in setup() and whenever the angle should start fresh
void updateAngles(Attitude* att, const ImuData* data, float dt);  // call after every readImu, dt in s
