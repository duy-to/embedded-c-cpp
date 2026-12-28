#include "button_events.h"

static const uint32_t DEBOUNCE_INTERVAL_MS = 30;
static const uint32_t LONG_PRESSED_INTERVAL_MS = 800;

void buttonInit(ButtonTracker* b) {
  b->lastRawDown = false;
  b->lastRawChangeMs = 0;
  b->pressStartMs = 0;
  b->phase = BUTTON_PHASE_RELEASED;
}

ButtonEvent buttonUpdate(ButtonTracker* b, bool isDownNow, uint32_t nowMs) {
  if (isDownNow != b->lastRawDown) {
    b->lastRawChangeMs = nowMs;
    b->lastRawDown = isDownNow;
  }
  if (nowMs - b->lastRawChangeMs <DEBOUNCE_INTERVAL_MS) {
    return BUTTON_EVENT_NONE;
  }

  switch (b->phase) {
    case BUTTON_PHASE_RELEASED:
      if (isDownNow) {
        b->pressStartMs = nowMs;
        b->phase = BUTTON_PHASE_PRESSED;
      }
      break;
    case BUTTON_PHASE_PRESSED:
      if (!isDownNow) {
        b->phase = BUTTON_PHASE_RELEASED;
        return BUTTON_EVENT_SHORT;
      }
      if (nowMs - b->pressStartMs >= LONG_PRESSED_INTERVAL_MS) {
        b->phase = BUTTON_PHASE_LONG_SENT;
        return BUTTON_EVENT_LONG;
      }
      break;
    case BUTTON_PHASE_LONG_SENT:
      if (!isDownNow) {
        b->phase = BUTTON_PHASE_RELEASED;
        return BUTTON_EVENT_NONE;
      }
      break;
  }
  return BUTTON_EVENT_NONE;
}