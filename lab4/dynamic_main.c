#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include "contract.h"

typedef float e_func(int x);

static void *lib;
static e_func *e_impl;

static int load(const char *path) {
	void *new_lib = dlopen(path, RTLD_LOCAL | RTLD_NOW);
	if (!new_lib) {
		fprintf(stderr, "error: cannot load %s: %s\n", path, dlerror());
		return -1;
	}
	e_func *f = (e_func *)dlsym(new_lib, "e");
	if (!f) {
		fprintf(stderr, "error: symbol 'e' not found in %s\n", path);
		dlclose(new_lib);
		return -1;
	}
	if (lib) dlclose(lib);
	lib = new_lib;
	e_impl = f;
	return 0;
}

int main(int argc, char **argv) {
	if (argc != 3) {
		fprintf(stderr, "usage: %s ./lib1.so ./lib2.so\n", argv[0]);
		return EXIT_FAILURE;
	}
	const char *paths[2] = {argv[1], argv[2]};
	int cur = 0;
	if (load(paths[cur]) != 0) return EXIT_FAILURE;
	printf("Загружена: %s\n", paths[cur]);
	printf("Команды: \"0\" - сменить реализацию, \"1 x\" - e(x), Ctrl+D - выход\n");

	char line[256];
	while (fgets(line, sizeof(line), stdin)) {
		int cmd, x;
		if (sscanf(line, "%d", &cmd) != 1) {
			fprintf(stderr, "error: bad command\n");
			continue;
		}
		if (cmd == 0) {
			int next = 1 - cur;
			if (load(paths[next]) == 0) {
				cur = next;
				printf("Переключено на: %s\n", paths[cur]);
			}
		} else if (cmd == 1) {
			if (sscanf(line, "%d %d", &cmd, &x) != 2) {
				fprintf(stderr, "error: expected 1 integer argument\n");
				continue;
			}
			printf("e(%d) = %.10f\n", x, e_impl(x));
		} else {
			fprintf(stderr, "error: unknown command %d\n", cmd);
		}
	}
	if (lib) dlclose(lib);
	return EXIT_SUCCESS;
}
