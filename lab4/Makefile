CC = cc
CFLAGS = -Wall -Wextra -O2

all: libimpl1.so libimpl2.so static_main dynamic_main

libimpl1.so: impl1.c contract.h
	$(CC) $(CFLAGS) -fPIC -shared -o $@ impl1.c -lm

libimpl2.so: impl2.c contract.h
	$(CC) $(CFLAGS) -fPIC -shared -o $@ impl2.c -lm

static_main: static_main.c libimpl1.so
	$(CC) $(CFLAGS) -o $@ static_main.c -L. -limpl1 -Wl,-rpath,'$$ORIGIN'

dynamic_main: dynamic_main.c
	$(CC) $(CFLAGS) -o $@ dynamic_main.c -ldl

clean:
	rm -f *.so static_main dynamic_main