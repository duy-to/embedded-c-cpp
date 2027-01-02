#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "button_events.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  bool isLedOn;
  int intervalIndex;
  uint32_t lastBlinkMs;
} SpeedBlinker;

void speedInit(SpeedBlinker* sb);
void speedHandleEvent(SpeedBlinker* sb, ButtonEvent ev);
bool speedUpdate(SpeedBlinker* sb, uint32_t nowMs);
int speedIntervalMs(const SpeedBlinker* sb);
int speedPercent(const SpeedBlinker* sb);
int speedLevel(const SpeedBlinker* sb);

#ifdef __cplusplus
}
#endif
