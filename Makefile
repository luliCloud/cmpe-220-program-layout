CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS ?=
override CPPFLAGS += -I.

BUILD_DIR := build
TEST_BUILD_DIR := build/tests

CPU_APP := $(BUILD_DIR)/cmpe220_cpu
FACTORIAL_APP := $(BUILD_DIR)/factorial_reference
MEMORY_TEST := $(TEST_BUILD_DIR)/test_memory
SPECIAL_REGISTERS_TEST := $(TEST_BUILD_DIR)/test_special_registers
ALU_TEST := $(TEST_BUILD_DIR)/test_alu
CPU_TEST := $(TEST_BUILD_DIR)/test_cpu
MEMORY_LAYOUT_TEST := $(TEST_BUILD_DIR)/test_memory_layout
TRACE_TEST := $(TEST_BUILD_DIR)/test_trace

.PHONY: all test run run-c clean

all: test

test: $(MEMORY_TEST) $(SPECIAL_REGISTERS_TEST) $(ALU_TEST) $(CPU_TEST) $(MEMORY_LAYOUT_TEST) $(TRACE_TEST) $(CPU_APP) $(FACTORIAL_APP)
	$(MEMORY_TEST)
	$(SPECIAL_REGISTERS_TEST)
	$(ALU_TEST)
	$(CPU_TEST)
	$(MEMORY_LAYOUT_TEST)
	$(TRACE_TEST)
	$(FACTORIAL_APP)
	$(CPU_APP)
	$(MEMORY_TEST) --print-fixture > $(TEST_BUILD_DIR)/memory_print.actual
	diff -u tests/expected/memory_print.txt $(TEST_BUILD_DIR)/memory_print.actual
	@echo "All tests passed."

run: $(CPU_APP)
	$(CPU_APP)

run-c: $(FACTORIAL_APP)
	$(FACTORIAL_APP)

$(CPU_APP): main.c trace.c trace.h programs/factorial_program.c programs/factorial_program.h \
	cpu.c cpu.h alu.c alu.h gpr.c gpr.h memory.c memory.h memory_layout.h \
	special_registers.c special_registers.h flags.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) \
	main.c trace.c programs/factorial_program.c cpu.c alu.c gpr.c memory.c \
	special_registers.c -o $@

$(FACTORIAL_APP): programs/factorial.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) programs/factorial.c -o $@

$(MEMORY_TEST): tests/test_memory.c memory.c memory.h memory_layout.h special_registers.h flags.h | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -I. tests/test_memory.c memory.c -o $@

$(SPECIAL_REGISTERS_TEST): tests/test_special_registers.c special_registers.c special_registers.h alu.c alu.h gpr.c gpr.h memory.c memory.h memory_layout.h flags.h | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -I. tests/test_special_registers.c special_registers.c alu.c gpr.c memory.c -o $@

$(ALU_TEST): tests/test_alu.c alu.c alu.h cpu.c cpu.h gpr.c gpr.h memory.c memory.h memory_layout.h special_registers.c special_registers.h flags.h | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -I. tests/test_alu.c alu.c cpu.c gpr.c memory.c special_registers.c -o $@

$(CPU_TEST): tests/test_cpu.c programs/factorial_program.c programs/factorial_program.h \
	cpu.c cpu.h opcode.h alu.c alu.h gpr.c gpr.h memory.c memory.h \
	memory_layout.h special_registers.c special_registers.h flags.h | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -I. tests/test_cpu.c programs/factorial_program.c \
		cpu.c alu.c gpr.c memory.c special_registers.c -o $@

$(MEMORY_LAYOUT_TEST): tests/test_memory_layout.c memory_layout.h cpu.c cpu.h opcode.h alu.c alu.h gpr.c gpr.h memory.c memory.h special_registers.c special_registers.h flags.h | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -I. tests/test_memory_layout.c cpu.c alu.c gpr.c memory.c special_registers.c -o $@

$(TRACE_TEST): tests/test_trace.c trace.c trace.h cpu.h gpr.c gpr.h | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -I. tests/test_trace.c trace.c gpr.c -o $@

$(BUILD_DIR):
	mkdir -p $@

$(TEST_BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
