CC = gcc
CFLAGS = -shared -fPIC -Wall
LDFLAGS = -ldl $(shell pkg-config --cflags --libs dbus-1)

SRC_DIR = src
BUILD_DIR = build
SRC = $(SRC_DIR)/appid_notifier.c
TARGET = $(BUILD_DIR)/libappid_notifier.so

PREFIX ?= /usr/local
INSTALL_DIR = $(PREFIX)/lib

all: $(TARGET)

$(TARGET): $(SRC) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

install: $(TARGET)
	install -Dm644 $(TARGET) -t $(INSTALL_DIR)

clean:
	rm -rf $(BUILD_DIR)

rebuild: clean all

.PHONY: all install clean rebuild
