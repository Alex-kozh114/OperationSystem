#include <math.h>
#include "contract.h"

float sin_integral(float a, float b, float e) {
	if (e <= 0.0f || a == b) {
		return 0.0f;
	}
	if (a > b) {
		return -sin_integral(b, a, e);
	}
	double sum = 0.0;
	long n = (long)ceil(((double)b - a) / e);
	for (long i = 0; i < n; i++) {
		double x0 = (double)a + (double)i * e;
		double x1 = x0 + e;
		if (x1 > b) {
			x1 = b;
		}
		sum += (sin(x0) + sin(x1)) / 2.0 * (x1 - x0);
	}
	return (float)sum;
}

float area(float a, float b) {
	return a * b / 2.0f;
}