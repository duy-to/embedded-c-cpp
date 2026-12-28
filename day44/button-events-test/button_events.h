#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  BUTTON_EVENT_NONE,
  BUTTON_EVENT_SHORT,
  BUTTON_EVENT_LONG
} ButtonEvent;

typedef enum {
  BUTTON_PHASE_RELEASED,   
  BUTTON_PHASE_PRESSED,    
  BUTTON_PHASE_LONG_SENT   
} ButtonPhase;

typedef struct {
  bool lastRawDown;          // isDownNow from the previous call
  uint32_t lastRawChangeMs;  // when the raw value last changed (debounce)
  uint32_t pressStartMs;     // when the trusted press began (800 ms)
  ButtonPhase phase;         // where the button is now
} ButtonTracker;

void buttonInit(ButtonTracker* b);
ButtonEvent buttonUpdate(ButtonTracker* b, bool isDownNow, uint32_t nowMs);

#ifdef __cplusplus
}
#endif