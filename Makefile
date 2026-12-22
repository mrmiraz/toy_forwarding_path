
CC = gcc

CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g

INCLUDES = -Iinclude

TARGET = router

SRC = src/main.c \
      src/router.c \
      src/forwarding.c \
      src/ethernet.c \
      src/ipv4.c \
      src/routing.c \
      src/arp.c \
      src/packet.c

BUILD_DIR = build

OBJ = $(SRC:src/%.c=$(BUILD_DIR)/%.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

.PHONY: all run clean
