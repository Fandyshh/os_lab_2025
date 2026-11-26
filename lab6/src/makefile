CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_DEFAULT_SOURCE -I.
LDFLAGS = -pthread -L. -lcommon

all: client server

common.o: common.c common.h
	$(CC) $(CFLAGS) -c common.c -o common.o

libcommon.a: common.o
	ar rcs libcommon.a common.o

client: client.c libcommon.a
	$(CC) $(CFLAGS) client.c -o client $(LDFLAGS)

server: server.c libcommon.a
	$(CC) $(CFLAGS) server.c -o server $(LDFLAGS)

clean:
	rm -f client server *.o *.a

.PHONY: all clean