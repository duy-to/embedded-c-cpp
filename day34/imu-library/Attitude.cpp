// Attitude.cpp: complementary filter, gyro for fast moves, accel to stop drift.
#include "Attitude.h"

static const float GYRO_WEIGHT = 0.98;  // accel weight = 1 - GYRO_WEIGHT

void resetAttitude(Attitude* att) {
  att->isFirstRead = true;  // next updateAngles starts from the accel angle
}

void updateAngles(Attitude* att, const ImuData* data, float dt) {
  // accel angles: fresh every call, no history needed -> local
  float accRoll = atan2(data->ay, data->az) * RAD_TO_DEG;
  float accPitch = atan2(-data->ax, sqrt(data->ay * data->ay + data->az * data->az)) * RAD_TO_DEG;

  if (att->isFirstRead) {  // start from the accel angle, no ramp from 0
    att->roll = accRoll;
    att->pitch = accPitch;
    att->isFirstRead = false;
  } else {
    // old angle + gyro step (integrate), pulled slightly toward accel
    att->roll = GYRO_WEIGHT * (att->roll + data->gx * dt) + (1 - GYRO_WEIGHT) * accRoll;     // roll pairs with gx
    att->pitch = GYRO_WEIGHT * (att->pitch + data->gy * dt) + (1 - GYRO_WEIGHT) * accPitch;  // pitch pairs with gy
  }
}
