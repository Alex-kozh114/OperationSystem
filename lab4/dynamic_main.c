#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>

typedef float sin_integral_func(float a, float b, float e);
typedef float area_func(float a, float b);

static void *lib;
static sin_integral_func *sin_integral_impl;
static area_func *area_impl;

static int load(const char *path) {
	void *new_lib = dlopen(path, RTLD_LOCAL | RTLD_NOW);
	if (!new_lib) {
		fprintf(stderr, "error: cannot load %s: %s\n", path, dlerror());
		return -1;
	}
	sin_integral_func *f1 = (sin_integral_func *)dlsym(new_lib, "sin_integral");
	area_func *f2 = (area_func *)dlsym(new_lib, "area");
	if (!f1 || !f2) {
		fprintf(stderr, "error: required symbols not found in %s\n", path);
		dlclose(new_lib);
		return -1;
	}
	if (lib) {
		dlclose(lib);
	}
	lib = new_lib;
	sin_integral_impl = f1;
	area_impl = f2;
	return 0;
}

int main(int argc, char **argv) {
	if (argc != 3) {
		fprintf(stderr, "usage: %s ./lib1.so ./lib2.so\n", argv[0]);
		return EXIT_FAILURE;
	}
	const char *paths[2] = {argv[1], argv[2]};
	int cur = 0;
	if (load(paths[cur]) != 0) {
		return EXIT_FAILURE;
	}
	printf("Загружена: %s\n", paths[cur]);
	printf("Команды: \"0\" - сменить реализацию, \"1 a b e\" - интеграл sin(x), \"2 a b\" - площадь, Ctrl+D - выход\n");

	char line[256];
	while (fgets(line, sizeof(line), stdin)) {
		int cmd;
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
			float a, b, e;
			if (sscanf(line, "%d %f %f %f", &cmd, &a, &b, &e) != 4) {
				fprintf(stderr, "error: expected 3 arguments: a b e\n");
				continue;
			}
			printf("sin_integral(%g, %g, %g) = %.8f\n", a, b, e, sin_integral_impl(a, b, e));
		} else if (cmd == 2) {
			float a, b;
			if (sscanf(line, "%d %f %f", &cmd, &a, &b) != 3) {
				fprintf(stderr, "error: expected 2 arguments: a b\n");
				continue;
			}
			printf("area(%g, %g) = %.8f\n", a, b, area_impl(a, b));
		} else {
			fprintf(stderr, "error: unknown command %d\n", cmd);
		}
	}
	if (lib) {
		dlclose(lib);
	}
	return EXIT_SUCCESS;
}