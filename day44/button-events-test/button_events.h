#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

  typedef enum { BUTTON_EVENT_NONE,
                 BUTTON_EVENT_SHORT,
                 BUTTON_EVENT_LONG } ButtonEvent;

  typedef struct {
    uint32_t pressedAt;
    uint32_t timerMs;
    bool isPressed;
    ButtonEvent currentEvent;
    
  } ButtonTracker;

  void buttonInit(ButtonTracker* b);

  ButtonEvent buttonUpdate(ButtonTracker* b, bool isDownNow, uint32_t nowMs);

#ifdef __cplusplus
}
#endif