CC     ?= gcc
CFLAGS ?= -Wall -Wextra -std=c17 -O2
TARGETS = tcpclient tcpserver udpclient udpserver 

all: $(TARGETS)

tcpserver: tcpserver.c
	$(CC) $(CFLAGS) -o $@ $<

tcpclient: tcpclient.c
	$(CC) $(CFLAGS) -o $@ $<

udpserver: udpserver.c
	$(CC) $(CFLAGS) -o $@ $<

udpclient: udpclient.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGETS)