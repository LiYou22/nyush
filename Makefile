CC = gcc
CFLAGS=-g -pedantic -std=gnu17 -Wall -Werror -Wextra

nyush: nyush.c
	$(CC) $(CFLAGS) nyush.c -o nyush

.PHONY: clean
clean:
	rm -f nyush
