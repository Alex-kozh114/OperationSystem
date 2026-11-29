#include <math.h>
#include "contract.h"

float e(int x) {
	if (x <= 0) {
		return 0.0f;
	}
	return powf(1.0f + 1.0f / (float)x, (float)x);
}
