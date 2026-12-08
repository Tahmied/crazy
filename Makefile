CC ?= clang
AR ?= ar
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude -Isrc
LDFLAGS ?=
BUILD ?= build
PREFIX ?= /usr/local

LIB := $(BUILD)/libcrazy.a
CLI := $(BUILD)/ckv
TEST := $(BUILD)/test_crazy
BENCH := $(BUILD)/bench

LIB_SRCS := $(filter-out src/bench.c,$(wildcard src/*.c))
LIB_OBJS := $(LIB_SRCS:src/%.c=$(BUILD)/%.o)
TEST_SRCS := $(wildcard tests/*.c)
TEST_OBJS := $(TEST_SRCS:tests/%.c=$(BUILD)/test_%.o)

.PHONY: all clean test check bench install uninstall

all: $(LIB) $(CLI) $(TEST)

$(BUILD):
	mkdir -p $(BUILD)

$(LIB): $(LIB_OBJS) | $(BUILD)
	$(AR) rcs $@ $^

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(BUILD)/test_%.o: tests/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(CLI): cli/main.c $(LIB) | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< $(LIB) $(LDFLAGS) -o $@

$(TEST): $(TEST_OBJS) $(LIB)
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ $(LDFLAGS) -o $@

$(BENCH): src/bench.c $(LIB) | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< $(LIB) $(LDFLAGS) -o $@

test: $(TEST)
	./$(TEST)

check: test $(CLI)
	sh scripts/smoke.sh ./$(CLI)
	python3 scripts/fuzz_wal.py ./$(CLI)

bench: $(BENCH)
	./$(BENCH)

install: $(LIB)
	mkdir -p $(DESTDIR)$(PREFIX)/include $(DESTDIR)$(PREFIX)/lib
	cp include/*.h $(DESTDIR)$(PREFIX)/include/
	cp $(LIB) $(DESTDIR)$(PREFIX)/lib/

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/lib/libcrazy.a
	rm -f $(addprefix $(DESTDIR)$(PREFIX)/include/,$(notdir $(wildcard include/*.h)))

clean:
	rm -rf $(BUILD)
