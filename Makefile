CC = gcc
CFLAGS = -O2 -g -std=c11 -Iinclude -pthread
LDFLAGS = -pthread

SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)

BIN_DIR = bin
BIN = $(BIN_DIR)/rescue_route

all: $(BIN)

$(BIN): $(OBJ) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDFLAGS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -f src/*.o $(BIN)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: all clean
