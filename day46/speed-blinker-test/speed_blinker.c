#include "speed_blinker.h"

static const int SPEED_INTERVALS_MS[] = { 800, 400, 200, 100 };
static const int SPEED_PERCENTS[] = { 0, 33, 66, 100 };
static const int SPEED_COUNT = sizeof(SPEED_INTERVALS_MS) / sizeof(SPEED_INTERVALS_MS[0]);

void speedInit(SpeedBlinker* sb) {
  sb->isLedOn = false;
  sb->intervalIndex = 0;
  sb->lastBlinkMs = 0;
}

void speedHandleEvent(SpeedBlinker* sb, ButtonEvent ev) {
  if (ev == BUTTON_EVENT_SHORT) {
    sb->intervalIndex++;
    if (sb->intervalIndex >= SPEED_COUNT) { sb->intervalIndex = 0; }
  }
  if (ev == BUTTON_EVENT_LONG) {
    sb->intervalIndex = 0;
  }
}

bool speedUpdate(SpeedBlinker* sb, uint32_t nowMs) {
  if (nowMs - sb->lastBlinkMs >= SPEED_INTERVALS_MS[sb->intervalIndex]) {
    sb->lastBlinkMs = nowMs;
    sb->isLedOn = !sb->isLedOn;
  }
  return sb->isLedOn;
}

int speedIntervalMs(const SpeedBlinker* sb) {
  return SPEED_INTERVALS_MS[sb->intervalIndex];
}

int speedPercent(const SpeedBlinker* sb) {
  return SPEED_PERCENTS[sb->intervalIndex];
}

int speedLevel(const SpeedBlinker* sb) {
  return sb->intervalIndex;
}
