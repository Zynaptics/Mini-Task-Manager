CC = gcc
CFLAGS = -Wall -Wextra -pedantic -D_GNU_SOURCE -D_XOPEN_SOURCE=700
LDFLAGS = -lpthread -lncurses

all: mini-taskmgr

mini-taskmgr: main.o utils.o scheduler.o monitor.o
	$(CC) -o $@ $^ $(LDFLAGS)

main.o: main.c taskmgr.h
	$(CC) $(CFLAGS) -c main.c

utils.o: utils.c taskmgr.h
	$(CC) $(CFLAGS) -c utils.c

scheduler.o: scheduler.c taskmgr.h
	$(CC) $(CFLAGS) -c scheduler.c

monitor.o: monitor.c taskmgr.h
	$(CC) $(CFLAGS) -c monitor.c

clean:
	rm -f *.o mini-taskmgr

run: mini-taskmgr
	./mini-taskmgr

.PHONY: all clean run
