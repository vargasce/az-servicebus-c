CC = gcc
CFLAGS = -Iincludes -Wall -Wextra -std=gnu99 -g
CFLAGS += $(shell pkg-config --cflags libcjson 2>/dev/null)

LDFLAGS = $(shell pkg-config --libs libcjson 2>/dev/null)
LDFLAGS += -lcurl -lssl -lcrypto

SRC_DIR = src
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
BIN_TARGET = $(BUILD_DIR)/az-sbus-demo
CONFIG_FILE = connection.json

SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

.PHONY: all clean copy-config preproc

all: $(BIN_TARGET) copy-config

$(OBJ_DIR):
	mkdir -p $@

$(BUILD_DIR):
	mkdir -p $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_TARGET): $(OBJECTS) | $(BUILD_DIR)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)  # ← LDFLAGS al final

copy-config: $(BIN_TARGET)
	cp $(CONFIG_FILE) $(BUILD_DIR)/

clean:
	rm -rf $(BUILD_DIR)

preproc:
	mkdir -p $(BUILD_DIR)/preproc
	for f in $(SOURCES); do \
		out=$$(echo $$f | sed 's|$(SRC_DIR)/||; s|.c$$|.i|'); \
		$(CC) $(CFLAGS) -E $$f -o $(BUILD_DIR)/preproc/$$out; \
	done