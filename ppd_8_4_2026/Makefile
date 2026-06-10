CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = pl0.exe
OBJS = main.o scanner.o parser.o error.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

main.o: main.c scanner.h parser.h error.h
scanner.o: scanner.c scanner.h
parser.o: parser.c parser.h scanner.h error.h
error.o: error.c error.h scanner.h

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	del /Q $(OBJS) $(TARGET) 2>NUL || exit 0
