#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "memory.h"

static int tests_run;
static int tests_failed;

#define CHECK(condition)                                                        \
    do {                                                                        \
        tests_run++;                                                            \
        if (!(condition)) {                                                     \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            tests_failed++;                                                     \
        }                                                                       \
    } while (0)

static void test_initialization(void) {
    Memory memory;
    memset(memory.data, 0xA5, sizeof(memory.data));

    init_memory(&memory);

    for (size_t index = 0; index < MEMORY_SIZE; index++) {
        CHECK(memory.data[index] == 0);
    }

    init_memory(NULL);
}

static void test_word_round_trip_and_byte_order(void) {
    Memory memory;
    SpecialRegisters registers = {0};
    init_memory(&memory);

    registers.mar = 0x0002;
    registers.mdr = 0xABCD;
    CHECK(write_memory(&memory, &registers) == 1);
    CHECK(memory.data[2] == 0xCD);
    CHECK(memory.data[3] == 0xAB);

    registers.mdr = 0; // Clear the MDR before reading back
    CHECK(read_memory(&memory, &registers) == 1); // Read back the word we just wrote
    CHECK(registers.mdr == 0xABCD); // Verify that the MDR contains the correct value after reading
}

static void test_first_and_last_words(void) {
    Memory memory;
    SpecialRegisters registers = {0};
    init_memory(&memory);

    registers.mar = 0;
    registers.mdr = 0x1234;
    CHECK(write_memory(&memory, &registers) == 1);

    registers.mar = MEMORY_SIZE - 2;
    registers.mdr = 0xFEDC; // 0XFE written to MEMORY_SIZE - 2, 0xDC written to MEMORY_SIZE - 1
    CHECK(write_memory(&memory, &registers) == 1);
    registers.mdr = 0;
    CHECK(read_memory(&memory, &registers) == 1);
    CHECK(registers.mdr == 0xFEDC);
}

static void test_invalid_addresses_do_not_change_state(void) {
    Memory memory;
    SpecialRegisters registers = {0};
    init_memory(&memory);
    memset(memory.data, 0x5A, sizeof(memory.data));

    registers.mar = 1;
    registers.mdr = 0xBEEF;
    CHECK(write_memory(&memory, &registers) == 0);
    CHECK(memory.data[0] == 0x5A);
    CHECK(memory.data[1] == 0x5A);
    CHECK(read_memory(&memory, &registers) == 0);
    CHECK(registers.mdr == 0xBEEF); // MDR should remain unchanged after a failed read

    registers.mar = MEMORY_SIZE;
    CHECK(write_memory(&memory, &registers) == 0);
    CHECK(read_memory(&memory, &registers) == 0);

    registers.mar = UINT16_MAX;
    CHECK(write_memory(&memory, &registers) == 0);
    CHECK(read_memory(&memory, &registers) == 0);
}

static void test_null_arguments_fail_safely(void) {
    Memory memory;
    SpecialRegisters registers = {0};
    init_memory(&memory);

    CHECK(read_memory(NULL, &registers) == 0);
    CHECK(read_memory(&memory, NULL) == 0);
    CHECK(write_memory(NULL, &registers) == 0);
    CHECK(write_memory(&memory, NULL) == 0);
}

static void print_fixture(void) {
    Memory memory;
    SpecialRegisters registers = {0};
    init_memory(&memory);

    registers.mar = 0x00FC;
    registers.mdr = 0x1234;
    write_memory(&memory, &registers);
    registers.mar = 0x00FE;
    registers.mdr = 0xABCD;
    write_memory(&memory, &registers);

    print_memory(&memory, 0x00FC, 4);
    print_memory(&memory, 0, 0);
    print_memory(&memory, 1, 1);
    print_memory(NULL, 0, 1);
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--print-fixture") == 0) {
        print_fixture();
        return 0;
    }

    test_initialization();
    test_word_round_trip_and_byte_order();
    test_first_and_last_words();
    test_invalid_addresses_do_not_change_state();
    test_null_arguments_fail_safely();

    if (tests_failed != 0) {
        fprintf(stderr, "%d of %d memory checks failed.\n", tests_failed, tests_run);
        return 1;
    }

    printf("Memory: %d checks passed.\n", tests_run);
    return 0;
}

/** how to run:
 * // in the root of the project
 *  make test
 *  cd build/tests
 *  ./test_memory
 * 
 * How to clean:
 * // in the root of the project
 * make clean
 */
