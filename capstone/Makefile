CC = cc
CFLAGS = -Wall -Wextra -g
LIBS =
ifeq ($(shell uname),Linux)
LIBS += -lrt
endif

all: server client

server: server.c common.h
	$(CC) $(CFLAGS) -o server server.c $(LIBS)

client: client.c common.h
	$(CC) $(CFLAGS) -o client client.c $(LIBS)

clean:
	rm -f server client