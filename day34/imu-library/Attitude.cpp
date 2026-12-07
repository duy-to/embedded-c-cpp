// Attitude.cpp: Duy's complementary filter from tilt-angle (Day 33).
#include "Attitude.h"

static const float GYRO_WEIGHT = 0.98;  // accel weight = 1 - GYRO_WEIGHT

void resetAttitude(Attitude* att) {
  att->roll = 0;
  att->pitch = 0;
  att->accRoll = 0;
  att->accPitch = 0;
  att->gyroRoll = 0;
  att->isFirstRead = true;
}

void updateAttitude(Attitude* att, const ImuData* data, float dt) {
  att->accRoll = atan2(data->ay, data->az) * RAD_TO_DEG;
  att->accPitch = atan2(-data->ax, sqrt(data->ay * data->ay + data->az * data->az)) * RAD_TO_DEG;
  if (att->isFirstRead) {  // start from the accel angle, no 2 s ramp from 0
    att->roll = att->accRoll;
    att->pitch = att->accPitch;
    att->gyroRoll = att->accRoll;
    att->isFirstRead = false;
  } else {
    att->gyroRoll = att->gyroRoll + data->gx * dt;
    // roll: around X, pairs with gx. pitch: around Y, pairs with gy.
    att->roll = GYRO_WEIGHT * (att->roll + data->gx * dt) + (1 - GYRO_WEIGHT) * att->accRoll;
    att->pitch = GYRO_WEIGHT * (att->pitch + data->gy * dt) + (1 - GYRO_WEIGHT) * att->accPitch;
  }
}
