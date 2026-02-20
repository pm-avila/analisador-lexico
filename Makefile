CC = gcc
CFLAGS = -Wall -Wextra -std=c99
SRCS = src/lexer.c src/main.c
OBJS = $(SRCS:.c=.o)
TARGET = lexer

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

src/lexer.o: src/lexer.c src/lexer.h
	$(CC) $(CFLAGS) -c src/lexer.c -o src/lexer.o

src/main.o: src/main.c src/lexer.h
	$(CC) $(CFLAGS) -c src/main.c -o src/main.o

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
