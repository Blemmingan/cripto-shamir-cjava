CC = gcc
CFLAGS = -Wall -Wextra -O2 -Isrc

SRCS = src/main.c src/bmp.c src/permutation.c src/shamir.c src/steg.c
OBJS = $(SRCS:.c=.o)
TARGET = visualSSS

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
