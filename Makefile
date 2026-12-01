CC = gcc
CFLAGS = -Wall -Werror -g
SRC = $(wildcard *.c)
OBJ = $(SRC:%.c=%.o)
LIB = -lpthread
TARGET = main

all: $(TARGET)

$(TARGET): $(OBJ)
	@echo "-- Compilation of object files --"
	@echo "]=> Obtaining the executable file..."
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)
	@echo "]=> Compiled under name: main"

%.o : %.c
	$(CC) $(CFLAGS) $(LIB) -c $< -o $@

clean:
	@echo "Cleaning up build..."
	rm -rf $(OBJ) $(TARGET)

.PHONY: all clean
