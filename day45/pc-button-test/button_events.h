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
	bool lastRawDown;
	uint32_t lastRawChangeMs;
	uint32_t pressStartMs;
	ButtonPhase phase;
} ButtonTracker;

void buttonInit(ButtonTracker* b);
ButtonEvent buttonUpdate(ButtonTracker* b, bool isDownNow, uint32_t nowMs);

#ifdef __cplusplus
}
#endif
