CC = gcc
CFLAGS =-g -pedantic -std=gnu17 -Wall -Werror -Wextra -MMD -MP
TARGET = nyush

SRCS = nyush.c parser.c jobs.c
OBJS = $(SRCS:.c=.o)
DEPS = $(SRCS:.c=.d)

all : $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o : %.c
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean all
clean:
	rm -f $(TARGET) $(OBJS) $(DEPS)

-include $(DEPS)
