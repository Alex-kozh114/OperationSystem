#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "contract.h"

int main(void) {
	char line[256];
	printf("Команды: \"1 x\" - посчитать e(x), Ctrl+D - выход\n");
	while (fgets(line, sizeof(line), stdin)) {
		int cmd, x;
		if (sscanf(line, "%d", &cmd) != 1) {
			fprintf(stderr, "error: bad command\n");
			continue;
		}
		if (cmd == 1) {
			if (sscanf(line, "%d %d", &cmd, &x) != 2) {
				fprintf(stderr, "error: expected 1 integer argument\n");
				continue;
			}
			printf("e(%d) = %.10f\n", x, e(x));
		} else {
			fprintf(stderr, "error: unknown command %d\n", cmd);
		}
	}
	return EXIT_SUCCESS;
}
