CC = gcc
CFLAGS = -Wall -Werror -O2

all: wish

wish: src/wish.c
	$(CC) $(CFLAGS) -o wish src/wish.c

clean:
	rm -f wish
