CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror

TEST_BUILD_DIR := build/tests
MEMORY_TEST := $(TEST_BUILD_DIR)/test_memory
SPECIAL_REGISTERS_TEST := $(TEST_BUILD_DIR)/test_special_registers

.PHONY: all test clean

all: test

test: $(MEMORY_TEST) $(SPECIAL_REGISTERS_TEST)
	$(MEMORY_TEST)
	$(SPECIAL_REGISTERS_TEST)
	$(MEMORY_TEST) --print-fixture > $(TEST_BUILD_DIR)/memory_print.actual
	diff -u tests/expected/memory_print.txt $(TEST_BUILD_DIR)/memory_print.actual
	@echo "All tests passed."

$(MEMORY_TEST): tests/test_memory.c memory.c memory.h special_registers.h flags.h | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -I. tests/test_memory.c memory.c -o $@

$(SPECIAL_REGISTERS_TEST): tests/test_special_registers.c special_registers.c special_registers.h alu.c alu.h flags.h | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -I. tests/test_special_registers.c special_registers.c alu.c -o $@

$(TEST_BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf build
