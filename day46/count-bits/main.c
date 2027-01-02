#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>

int countBits(uint8_t x) {
	int counter = 0;
	while (x != 0) {
		if((x & 1) == 1) {
			counter++;
		}
		x = x >> 1;
	}
	return counter;
}

int main(void)
{
	assert(countBits(0) == 0);
	assert(countBits(0b1011) == 3);
	assert(countBits(255) == 8);
	assert(countBits(0b10000000) == 1);
	assert(countBits(1) == 1);
	printf("ALL TESTS PASSED\n");
	return 0;
}