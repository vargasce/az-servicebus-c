# Detectar flags de cJSON vía pkg-config
CJSON_CFLAGS := $(shell pkg-config --cflags libcjson 2>/dev/null)
CJSON_LDFLAGS := $(shell pkg-config --libs libcjson 2>/dev/null)

# Si pkg-config falla, usar valores por defecto
ifeq ($(strip $(CJSON_CFLAGS)),)
	CJSON_CFLAGS := -I/usr/include
endif
ifeq ($(strip $(CJSON_LDFLAGS)),)
	CJSON_LDFLAGS := -lcjson
endif

CC = gcc
CFLAGS = -Iincludes -Wall -Wextra -std=c99 -g $(CJSON_CFLAGS)
LDFLAGS = $(CJSON_LDFLAGS)

SRC_DIR = src
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
BIN_TARGET = $(BUILD_DIR)/az-sbus-demo

SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

.PHONY: all clean

all: $(BIN_TARGET)

$(OBJ_DIR):
	mkdir -p $@

$(BUILD_DIR):
	mkdir -p $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_TARGET): $(OBJECTS) | $(BUILD_DIR)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

clean:
	rm -rf $(BUILD_DIR)
