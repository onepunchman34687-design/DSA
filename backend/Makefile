# FriendSpace C backend
CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Isrc/c
LDFLAGS =
UNAME_S := $(shell uname -s 2>/dev/null)

ifeq ($(OS),Windows_NT)
WINDOWS = 1
else ifneq (,$(findstring _NT,$(UNAME_S)))
WINDOWS = 1
endif

ifdef WINDOWS
LDFLAGS += -lws2_32
TARGET = friendspace.exe
else
TARGET = friendspace
endif

SRC = src/c/main.c src/c/graph.c src/c/server.c

all: $(TARGET)

$(TARGET): $(SRC) src/c/graph.h src/c/server.h
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS)

clean:
	rm -f friendspace friendspace.exe

.PHONY: all clean
