#include <stdio.h>
#include "button_events.h"

ButtonTracker button;

uint32_t startTimeMs[] = { 1000, 200, 100, 405 };
uint32_t endTimeMs[] = { 2500, 215, 400, 410 };

int main(void) {
	for (int i = 0; i < 4; i++) {
		buttonInit(&button);
		for (uint32_t t = 0; t <= 3000; t++) {
			bool fakeDown = (startTimeMs[i] <= t && t < endTimeMs[i]);
			ButtonEvent event = buttonUpdate(&button, fakeDown, t);
			if (event == BUTTON_EVENT_SHORT) {
				printf("short @ %lu\n", (unsigned long)t);
			} else if (event == BUTTON_EVENT_LONG) {
				printf("long @ %lu\n", (unsigned long)t);
			}
		}
	}
	return 0;
}
