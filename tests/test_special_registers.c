#include <stdio.h>

#include "alu.h"
#include "memory.h"
#include "special_registers.h"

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
    SpecialRegisters registers = {
        .pc = 0x1111,
        .ir = 0x2222,
        .mar = 0x3333,
        .mdr = 0x4444,
        .flags = {
            .n = true, // n for negative
            .z = true, // z for zero
            .c = true, // c for carry
            .v = true, // v for overflow
        },
    };

    init_special_registers(&registers);

    CHECK(registers.pc == 0);
    CHECK(registers.ir == 0);
    CHECK(registers.mar == 0);
    CHECK(registers.mdr == 0);
    CHECK(registers.sp == MEMORY_SIZE);
    CHECK(registers.flags.n == false);
    CHECK(registers.flags.z == false);
    CHECK(registers.flags.c == false);
    CHECK(registers.flags.v == false);

    init_special_registers(NULL);
}

static void test_alu_updates_special_register_flags(void) {
    SpecialRegisters registers;
    init_special_registers(&registers);

    uint16_t result = alu_add(0xFFFF, 1, &registers.flags);

    CHECK(result == 0);
    CHECK(registers.flags.n == false);
    CHECK(registers.flags.z == true);
    CHECK(registers.flags.c == true);
    CHECK(registers.flags.v == false);

    result = alu_add(0x7FFF, 1, &registers.flags);

    CHECK(result == 0x8000);
    CHECK(registers.flags.n == true);
    CHECK(registers.flags.z == false);
    CHECK(registers.flags.c == false);
    CHECK(registers.flags.v == true);
}

int main(void) {
    test_initialization();
    test_alu_updates_special_register_flags();

    if (tests_failed != 0) {
        fprintf(
            stderr,
            "%d of %d special-register checks failed.\n",
            tests_failed,
            tests_run
        );
        return 1;
    }

    printf("Special registers: %d checks passed.\n", tests_run);
    return 0;
}
