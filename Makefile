CC     = gcc
CFLAGS = -std=gnu11 -Wall -Wextra -g
SRC    = $(wildcard src/*.c)

myshell: $(SRC) src/shell.h
	$(CC) $(CFLAGS) -o $@ $(SRC)

test: myshell
	sh tests/compare.sh

clean:
	rm -f myshell

.PHONY: test clean
