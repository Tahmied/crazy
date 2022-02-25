CC ?= clang
AR ?= ar
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude -Isrc
LDFLAGS ?=
BUILD ?= build

LIB := $(BUILD)/libcrazy.a
SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=$(BUILD)/%.o)

.PHONY: all clean test

all: $(LIB)

$(BUILD):
	mkdir -p $(BUILD)

$(LIB): $(OBJS) | $(BUILD)
	$(AR) rcs $@ $^

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

test: all
	@echo "no tests registered yet"

clean:
	rm -rf $(BUILD)
