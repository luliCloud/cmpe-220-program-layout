#include <stdio.h>
#include <string.h>

#include "alu.h"
#include "cpu.h"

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

static void check_flags(const Flags *flags, bool n, bool z, bool c, bool v) {
    CHECK(flags->n == n);
    CHECK(flags->z == z);
    CHECK(flags->c == c);
    CHECK(flags->v == v);
}

static void test_mod_inc_dec_neg(void) {
    Flags flags;
    uint16_t result = 0xFFFF;

    memset(&flags, 0, sizeof(flags));
    CHECK(alu_mod(0xC000, 0xC001, &result, &flags) == true);
    CHECK(result == 0xC000);
    check_flags(&flags, true, false, false, false);

    flags.n = true;
    flags.z = true;
    flags.c = true;
    flags.v = true;
    CHECK(alu_mod(10, 0, &result, &flags) == false);
    CHECK(result == 0xC000);
    check_flags(&flags, true, true, true, true);

    result = alu_inc(0x7FFF, &flags);
    CHECK(result == 0x8000);
    check_flags(&flags, true, false, false, true);

    result = alu_dec(0, &flags);
    CHECK(result == 0xFFFF);
    check_flags(&flags, true, false, false, false);

    result = alu_neg(0x8000, &flags);
    CHECK(result == 0x8000);
    check_flags(&flags, true, false, false, true);

    result = alu_neg(0, &flags);
    CHECK(result == 0);
    check_flags(&flags, false, true, true, false);
}

static void test_shifts(void) {
    Flags flags;
    uint16_t result;

    result = alu_shl(0x0001, 0, &flags);
    CHECK(result == 0x0001);
    check_flags(&flags, false, false, false, false);

    result = alu_shl(0x8000, 1, &flags);
    CHECK(result == 0);
    check_flags(&flags, false, true, true, false);

    result = alu_shl(0x0001, 15, &flags);
    CHECK(result == 0x8000);
    check_flags(&flags, true, false, false, false);

    result = alu_shl(0xFFFF, 16, &flags);
    CHECK(result == 0);
    check_flags(&flags, false, true, true, false);

    result = alu_shl(0x0001, 17, &flags);
    CHECK(result == 0);
    check_flags(&flags, false, true, false, false);

    result = alu_shr(0x0001, 1, &flags);
    CHECK(result == 0);
    check_flags(&flags, false, true, true, false);

    result = alu_shr(0x8000, 1, &flags);
    CHECK(result == 0x4000);
    check_flags(&flags, false, false, false, false);

    result = alu_shr(0x8000, 16, &flags);
    CHECK(result == 0);
    check_flags(&flags, false, true, true, false);

    result = alu_sar(0x8000, 1, &flags);
    CHECK(result == 0xC000);
    check_flags(&flags, true, false, false, false);

    result = alu_sar(0x8001, 1, &flags);
    CHECK(result == 0xC000);
    check_flags(&flags, true, false, true, false);

    result = alu_sar(0x8000, 16, &flags);
    CHECK(result == 0xFFFF);
    check_flags(&flags, true, false, true, false);

    result = alu_sar(0x0001, 16, &flags);
    CHECK(result == 0);
    check_flags(&flags, false, true, false, false);
}

static void test_data_movement_and_control(void) {
    CPU cpu;
    Flags saved;
    init_cpu(&cpu);

    CHECK(cpu.halted == false);
    CHECK(cpu.spr.sp == MEMORY_SIZE);

    CHECK(alu_ldi(&cpu, 1, 0xABCD) == 1);
    CHECK(gpr_read(&cpu.gpr, 1) == 0xABCD);
    CHECK(alu_mov(&cpu, 2, 1) == 1);
    CHECK(gpr_read(&cpu.gpr, 2) == 0xABCD);
    CHECK(alu_mov(&cpu, 16, 1) == 0);
    CHECK(alu_ldi(NULL, 0, 1) == 0);

    CHECK(alu_store(&cpu, 1, 0x0010) == 1);
    CHECK(cpu.spr.mar == 0x0010);
    CHECK(cpu.spr.mdr == 0xABCD);
    gpr_write(&cpu.gpr, 3, 0x1111);
    CHECK(alu_load(&cpu, 3, 0x0010) == 1);
    CHECK(gpr_read(&cpu.gpr, 3) == 0xABCD);

    cpu.spr.mar = 0x0022;
    cpu.spr.mdr = 0x3333;
    CHECK(alu_load(&cpu, 3, 0x0001) == 0);
    CHECK(gpr_read(&cpu.gpr, 3) == 0xABCD);
    CHECK(cpu.spr.mar == 0x0022);
    CHECK(cpu.spr.mdr == 0x3333);
    CHECK(alu_store(&cpu, 1, 0x0001) == 0);
    CHECK(cpu.spr.mar == 0x0022);
    CHECK(cpu.spr.mdr == 0x3333);

    saved = cpu.spr.flags;
    CHECK(alu_jmp(&cpu, 0x0040) == 1);
    CHECK(cpu.spr.pc == 0x0040);
    CHECK(memcmp(&cpu.spr.flags, &saved, sizeof(saved)) == 0);

    CHECK(alu_push(&cpu, 1) == 1);
    CHECK(cpu.spr.sp == MEMORY_SIZE - 2);
    gpr_write(&cpu.gpr, 4, 0);
    CHECK(alu_pop(&cpu, 4) == 1);
    CHECK(gpr_read(&cpu.gpr, 4) == 0xABCD);
    CHECK(cpu.spr.sp == MEMORY_SIZE);
    CHECK(cpu.memory.data[MEMORY_SIZE - 2] == 0u);
    CHECK(cpu.memory.data[MEMORY_SIZE - 1] == 0u);
    CHECK(alu_pop(&cpu, 4) == 0);
    CHECK(gpr_read(&cpu.gpr, 4) == 0xABCD);

    cpu.spr.pc = 0x0010;
    CHECK(alu_call(&cpu, 0x0080) == 1);
    CHECK(cpu.spr.pc == 0x0080);
    CHECK(cpu.spr.sp == MEMORY_SIZE - 2);
    CHECK(alu_ret(&cpu) == 1);
    CHECK(cpu.spr.pc == 0x0010);
    CHECK(cpu.spr.sp == MEMORY_SIZE);
    CHECK(cpu.memory.data[MEMORY_SIZE - 2] == 0u);
    CHECK(cpu.memory.data[MEMORY_SIZE - 1] == 0u);
    CHECK(alu_ret(&cpu) == 0);
    CHECK(cpu.spr.pc == 0x0010);

    alu_nop(&cpu);
    CHECK(cpu.spr.pc == 0x0010);
    CHECK(cpu.halted == false);
    alu_halt(&cpu);
    CHECK(cpu.halted == true);
    alu_halt(NULL);
}

static void test_stack_stays_in_segment(void) {
    CPU cpu;
    init_cpu(&cpu);
    CHECK(alu_ldi(&cpu, 0, 0x0001) == 1);

    for (unsigned word = 0; word < STACK_CAPACITY_WORDS; word++) {
        CHECK(alu_push(&cpu, 0) == 1);
    }

    CHECK(cpu.spr.sp == STACK_LOW_ADDRESS);
    CHECK(alu_push(&cpu, 0) == 0);
    CHECK(cpu.spr.sp == STACK_LOW_ADDRESS);

    for (unsigned word = 0; word < STACK_CAPACITY_WORDS; word++) {
        CHECK(alu_pop(&cpu, 1) == 1);
    }

    CHECK(gpr_read(&cpu.gpr, 1) == 0x0001);
    CHECK(cpu.spr.sp == STACK_EMPTY_ADDRESS);
    CHECK(alu_pop(&cpu, 1) == 0);
}

int main(void) {
    test_mod_inc_dec_neg();
    test_shifts();
    test_data_movement_and_control();
    test_stack_stays_in_segment();

    if (tests_failed != 0) {
        fprintf(stderr, "%d of %d ALU checks failed.\n", tests_failed, tests_run);
        return 1;
    }

    printf("ALU: %d checks passed.\n", tests_run);
    return 0;
}
