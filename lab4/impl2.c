#include "contract.h"

float e(int x) {
	if (x < 0) {
		return 0.0f;
	}
	float sum = 1.0f;
	float term = 1.0f;
	for (int n = 1; n <= x; n++) {
		term /= (float)n;
		sum += term;
	}
	return sum;
}
