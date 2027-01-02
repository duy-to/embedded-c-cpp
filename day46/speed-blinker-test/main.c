#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include "speed_blinker.h"

int main(void) {
	SpeedBlinker led;

	// T1: blink at slowest speed
	speedInit(&led);
	assert(speedUpdate(&led, 0) == false);
	assert(speedUpdate(&led, 799) == false);
	assert(speedUpdate(&led, 800) == true);
	assert(speedUpdate(&led, 1599) == true);
	assert(speedUpdate(&led, 1600) == false);

	// T2: faster on each SHORT, wrap to slowest
	speedInit(&led);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	assert(speedPercent(&led) == 33);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	assert(speedPercent(&led) == 66);
	assert(speedLevel(&led) == 2);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	assert(speedPercent(&led) == 100);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	assert(speedPercent(&led) == 0);

	// T3: 3 SHORT then LONG -> 0 %, 800 ms
	speedInit(&led);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	speedHandleEvent(&led, BUTTON_EVENT_LONG);
	assert(speedPercent(&led) == 0);
	assert(speedIntervalMs(&led) == 800);

	// T4: SHORT then NONE -> still 33 %
	speedInit(&led);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	speedHandleEvent(&led, BUTTON_EVENT_NONE);
	assert(speedPercent(&led) == 33);

	// T5: change speed mid-way: update(800) -> SHORT -> update(1199) -> update(1200)
	speedInit(&led);
	assert(speedUpdate(&led, 800) == true);
	speedHandleEvent(&led, BUTTON_EVENT_SHORT);
	assert(speedUpdate(&led, 1199) == true);
	assert(speedUpdate(&led, 1200) == false);

	printf("ALL TESTS PASSED\n");
	return 0;
}
