#include <stdio.h>
#include <stdlib.h>
#include "contract.h"

int main(void) {
	char line[256];
	printf("Команды: \"1 a b e\" - интеграл sin(x), \"2 a b\" - площадь, Ctrl+D - выход\n");
	while (fgets(line, sizeof(line), stdin)) {
		int cmd;
		if (sscanf(line, "%d", &cmd) != 1) {
			fprintf(stderr, "error: bad command\n");
			continue;
		}
		if (cmd == 1) {
			float a, b, e;
			if (sscanf(line, "%d %f %f %f", &cmd, &a, &b, &e) != 4) {
				fprintf(stderr, "error: expected 3 arguments: a b e\n");
				continue;
			}
			printf("sin_integral(%g, %g, %g) = %.8f\n", a, b, e, sin_integral(a, b, e));
		} else if (cmd == 2) {
			float a, b;
			if (sscanf(line, "%d %f %f", &cmd, &a, &b) != 3) {
				fprintf(stderr, "error: expected 2 arguments: a b\n");
				continue;
			}
			printf("area(%g, %g) = %.8f\n", a, b, area(a, b));
		} else {
			fprintf(stderr, "error: unknown command %d\n", cmd);
		}
	}
	return EXIT_SUCCESS;
}