#include <stdio.h>

#include "cpu.h"
#include "programs/factorial_program.h"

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

static void check_decoded(
    uint16_t encoded,
    Opcode opcode,
    AddressingMode mode,
    uint8_t operand1,
    uint8_t operand2
) {
    DecodedInstruction decoded = decode_instruction(encoded);

    CHECK(decoded.opcode == opcode);
    CHECK(decoded.mode == mode);
    CHECK(decoded.operand1 == operand1);
    CHECK(decoded.operand2 == operand2);
}

static void test_opcode_values(void) {
    CHECK(MOV == 0);
    CHECK(LDI == 1);
    CHECK(LOAD == 2);
    CHECK(STORE == 3);
    CHECK(ADD == 4);
    CHECK(SUB == 5);
    CHECK(MUL == 6);
    CHECK(DIV == 7);
    CHECK(MOD == 8);
    CHECK(OR == 9);
    CHECK(AND == 10);
    CHECK(NOT == 11);
    CHECK(XOR == 12);
    CHECK(SHL == 13);
    CHECK(SHR == 14);
    CHECK(SAR == 15);
    CHECK(CMP == 16);
    CHECK(JMP == 17);
    CHECK(JE == 18);
    CHECK(JNE == 19);
    CHECK(JLT == 20);
    CHECK(JGT == 21);
    CHECK(PUSH == 22);
    CHECK(POP == 23);
    CHECK(CALL == 24);
    CHECK(RET == 25);
    CHECK(NOP == 26);
    CHECK(HALT == 27);
}

static void test_mode_values(void) {
    CHECK(MODE_REGISTER_REGISTER == 0);
    CHECK(MODE_REGISTER_IMMEDIATE == 1);
    CHECK(MODE_REGISTER_DIRECT_MEMORY == 2);
    CHECK(MODE_REGISTER_INDIRECT_MEMORY == 3);
    CHECK(MODE_DIRECT_MEMORY_REGISTER == 4);
    CHECK(MODE_INDIRECT_MEMORY_REGISTER == 5);
    CHECK(MODE_ADDRESS == 6);
    CHECK(MODE_RESERVED == 7);
}

static void test_encode_decode(void) {
    uint16_t encoded = encode_instruction(
        ADD,
        MODE_REGISTER_REGISTER,
        1,
        2
    );
    CHECK(encoded == 0x2104);
    check_decoded(encoded, ADD, MODE_REGISTER_REGISTER, 1, 2);

    encoded = encode_instruction(
        LDI,
        MODE_REGISTER_IMMEDIATE,
        0,
        8
    );
    CHECK(encoded == 0x8021);
    check_decoded(encoded, LDI, MODE_REGISTER_IMMEDIATE, 0, 8);

    encoded = encode_instruction(JMP, MODE_ADDRESS, 0xA, 0x2);
    CHECK(encoded == 0x2AD1);
    check_decoded(encoded, JMP, MODE_ADDRESS, 0xA, 0x2);

    encoded = encode_instruction(HALT, MODE_REGISTER_REGISTER, 0, 0);
    CHECK(encoded == 0x001B);
    check_decoded(encoded, HALT, MODE_REGISTER_REGISTER, 0, 0);
}

static void write_word(CPU *cpu, uint16_t address, uint16_t value) {
    cpu->memory.data[address] = (uint8_t)(value & 0xFFu);
    cpu->memory.data[address + 1] = (uint8_t)(value >> 8);
}

static uint16_t read_word(const CPU *cpu, uint16_t address) {
    return (uint16_t)cpu->memory.data[address] |
        ((uint16_t)cpu->memory.data[address + 1] << 8);
}

static void run_instruction(
    CPU *cpu,
    uint16_t address,
    Opcode opcode,
    AddressingMode mode,
    uint8_t operand1,
    uint8_t operand2
) {
    write_word(
        cpu,
        address,
        encode_instruction(opcode, mode, operand1, operand2)
    );
    cpu->spr.pc = address;
    execute_instruction(cpu);
}

static void test_fetch_and_data_movement(void) {
    CPU cpu;
    init_cpu(&cpu);

    uint16_t nop = encode_instruction(
        NOP,
        MODE_REGISTER_REGISTER,
        0,
        0
    );
    write_word(&cpu, 0, nop);
    execute_instruction(&cpu);
    CHECK(cpu.spr.ir == nop);
    CHECK(cpu.spr.pc == 2);
    CHECK(cpu.spr.mar == 0);
    CHECK(cpu.spr.mdr == nop);

    gpr_write(&cpu.gpr, 2, 0xBEEFu);
    run_instruction(&cpu, 0, MOV, MODE_REGISTER_REGISTER, 1, 2);
    CHECK(gpr_read(&cpu.gpr, 1) == 0xBEEFu);

    run_instruction(&cpu, 0, LDI, MODE_REGISTER_IMMEDIATE, 3, 0xA);
    CHECK(gpr_read(&cpu.gpr, 3) == 0x000Au);

    write_word(&cpu, 20, 0x1234u);
    run_instruction(&cpu, 0, LOAD, MODE_REGISTER_DIRECT_MEMORY, 4, 10);
    CHECK(gpr_read(&cpu.gpr, 4) == 0x1234u);

    gpr_write(&cpu.gpr, 5, 40);
    write_word(&cpu, 40, 0x5678u);
    run_instruction(&cpu, 0, LOAD, MODE_REGISTER_INDIRECT_MEMORY, 6, 5);
    CHECK(gpr_read(&cpu.gpr, 6) == 0x5678u);

    gpr_write(&cpu.gpr, 7, 0xABCDu);
    run_instruction(&cpu, 0, STORE, MODE_DIRECT_MEMORY_REGISTER, 12, 7);
    CHECK(read_word(&cpu, 24) == 0xABCDu);

    gpr_write(&cpu.gpr, 8, 48);
    gpr_write(&cpu.gpr, 9, 0xCAFEu);
    run_instruction(&cpu, 0, STORE, MODE_INDIRECT_MEMORY_REGISTER, 8, 9);
    CHECK(read_word(&cpu, 48) == 0xCAFEu);
}

static void test_arithmetic_and_logic_execution(void) {
    CPU cpu;
    init_cpu(&cpu);

    gpr_write(&cpu.gpr, 0, 10);
    gpr_write(&cpu.gpr, 1, 3);
    run_instruction(&cpu, 0, ADD, MODE_REGISTER_REGISTER, 0, 1);
    CHECK(gpr_read(&cpu.gpr, 0) == 13);

    run_instruction(&cpu, 0, SUB, MODE_REGISTER_IMMEDIATE, 0, 1);
    CHECK(gpr_read(&cpu.gpr, 0) == 12);

    run_instruction(&cpu, 0, MUL, MODE_REGISTER_REGISTER, 0, 1);
    CHECK(gpr_read(&cpu.gpr, 0) == 36);

    run_instruction(&cpu, 0, DIV, MODE_REGISTER_IMMEDIATE, 0, 4);
    CHECK(gpr_read(&cpu.gpr, 0) == 9);

    run_instruction(&cpu, 0, MOD, MODE_REGISTER_REGISTER, 0, 1);
    CHECK(gpr_read(&cpu.gpr, 0) == 0);
    CHECK(cpu.spr.flags.z == true);

    gpr_write(&cpu.gpr, 0, 0x00F0u);
    gpr_write(&cpu.gpr, 1, 0x0F0Fu);
    run_instruction(&cpu, 0, OR, MODE_REGISTER_REGISTER, 0, 1);
    CHECK(gpr_read(&cpu.gpr, 0) == 0x0FFFu);

    run_instruction(&cpu, 0, AND, MODE_REGISTER_IMMEDIATE, 0, 3);
    CHECK(gpr_read(&cpu.gpr, 0) == 3);

    run_instruction(&cpu, 0, XOR, MODE_REGISTER_REGISTER, 0, 1);
    CHECK(gpr_read(&cpu.gpr, 0) == 0x0F0Cu);

    run_instruction(&cpu, 0, NOT, MODE_REGISTER_REGISTER, 0, 0);
    CHECK(gpr_read(&cpu.gpr, 0) == 0xF0F3u);

    gpr_write(&cpu.gpr, 2, 1);
    run_instruction(&cpu, 0, SHL, MODE_REGISTER_REGISTER, 2, 2);
    CHECK(gpr_read(&cpu.gpr, 2) == 2);

    run_instruction(&cpu, 0, SHR, MODE_REGISTER_IMMEDIATE, 2, 1);
    CHECK(gpr_read(&cpu.gpr, 2) == 1);

    gpr_write(&cpu.gpr, 2, 0x8000u);
    run_instruction(&cpu, 0, SAR, MODE_REGISTER_IMMEDIATE, 2, 1);
    CHECK(gpr_read(&cpu.gpr, 2) == 0xC000u);

    gpr_write(&cpu.gpr, 3, 7);
    run_instruction(&cpu, 0, CMP, MODE_REGISTER_IMMEDIATE, 3, 7);
    CHECK(gpr_read(&cpu.gpr, 3) == 7);
    CHECK(cpu.spr.flags.z == true);

    run_instruction(&cpu, 0, ADD, MODE_ADDRESS, 3, 1);
    CHECK(gpr_read(&cpu.gpr, 3) == 7);

    run_instruction(&cpu, 0, DIV, MODE_REGISTER_IMMEDIATE, 3, 0);
    CHECK(gpr_read(&cpu.gpr, 3) == 7);
    CHECK(cpu.spr.flags.v == true);
}

static void test_branch_execution(void) {
    CPU cpu;
    init_cpu(&cpu);

    run_instruction(&cpu, 0, JMP, MODE_ADDRESS, 0, 2);
    CHECK(cpu.spr.pc == 0x20);

    run_instruction(&cpu, 0, JMP, MODE_ADDRESS, 1, 2);
    CHECK(cpu.spr.pc == 2);

    cpu.spr.flags.z = true;
    run_instruction(&cpu, 0, JE, MODE_ADDRESS, 0, 2);
    CHECK(cpu.spr.pc == 0x20);

    cpu.spr.flags.z = false;
    run_instruction(&cpu, 0, JNE, MODE_ADDRESS, 2, 2);
    CHECK(cpu.spr.pc == 0x22);

    cpu.spr.flags.n = true;
    cpu.spr.flags.v = false;
    run_instruction(&cpu, 0, JLT, MODE_ADDRESS, 4, 2);
    CHECK(cpu.spr.pc == 0x24);

    cpu.spr.flags.z = false;
    cpu.spr.flags.n = true;
    cpu.spr.flags.v = true;
    run_instruction(&cpu, 0, JGT, MODE_ADDRESS, 6, 2);
    CHECK(cpu.spr.pc == 0x26);

    cpu.spr.flags.z = true;
    run_instruction(&cpu, 0, JGT, MODE_ADDRESS, 8, 2);
    CHECK(cpu.spr.pc == 2);
}

static void test_stack_and_control_execution(void) {
    CPU cpu;
    init_cpu(&cpu);

    gpr_write(&cpu.gpr, 1, 0x1357u);
    run_instruction(&cpu, 0, PUSH, MODE_REGISTER_REGISTER, 1, 0);
    CHECK(cpu.spr.sp == MEMORY_SIZE - 2);
    CHECK(read_word(&cpu, MEMORY_SIZE - 2) == 0x1357u);

    run_instruction(&cpu, 2, POP, MODE_REGISTER_REGISTER, 2, 0);
    CHECK(gpr_read(&cpu.gpr, 2) == 0x1357u);
    CHECK(cpu.spr.sp == MEMORY_SIZE);
    CHECK(read_word(&cpu, MEMORY_SIZE - 2) == 0u);

    run_instruction(&cpu, 0, CALL, MODE_ADDRESS, 0, 2);
    CHECK(cpu.spr.pc == 0x20);
    CHECK(cpu.spr.sp == MEMORY_SIZE - 2);
    CHECK(read_word(&cpu, MEMORY_SIZE - 2) == 2);

    run_instruction(&cpu, 0x20, RET, MODE_REGISTER_REGISTER, 0, 0);
    CHECK(cpu.spr.pc == 2);
    CHECK(cpu.spr.sp == MEMORY_SIZE);
    CHECK(read_word(&cpu, MEMORY_SIZE - 2) == 0u);

    run_instruction(&cpu, 0, NOP, MODE_REGISTER_REGISTER, 0, 0);
    CHECK(cpu.spr.pc == 2);
    CHECK(cpu.halted == false);

    run_instruction(&cpu, 0, HALT, MODE_REGISTER_REGISTER, 0, 0);
    CHECK(cpu.halted == true);
    CHECK(cpu.spr.pc == 2);
    execute_instruction(&cpu);
    CHECK(cpu.spr.pc == 2);
}

static void test_factorial_program(void) {
    CPU cpu;
    unsigned cycles = 0u;
    unsigned call_count = 0u;
    unsigned return_count = 0u;
    uint16_t minimum_sp = STACK_EMPTY_ADDRESS;

    init_cpu(&cpu);
    /* Load the same recursive machine-code table used by the simulator. */
    for(size_t index = 0; index < FACTORIAL_PROGRAM_COUNT; index++) {
        write_word(
            &cpu,
            (uint16_t)(CODE_START + index * WORD_SIZE_BYTES),
            FACTORIAL_PROGRAM[index].machine_code
        );
    }
    write_word(&cpu, FACTORIAL_INPUT_ADDRESS, FACTORIAL_INPUT);
    write_word(&cpu, FACTORIAL_RESULT_ADDRESS, 0u);
    cpu.spr.pc = CODE_START;

    while(!cpu.halted && cycles < 64u) {
        DecodedInstruction instruction = decode_instruction(
            read_word(&cpu, cpu.spr.pc)
        );
        if(instruction.opcode == CALL) {
            call_count++;
        }else if(instruction.opcode == RET) {
            return_count++;
        }

        execute_instruction(&cpu);
        cycles++;

        if(cpu.spr.sp < minimum_sp) {
            minimum_sp = cpu.spr.sp;
        }
    }

    CHECK(cpu.halted == true);
    CHECK(cycles == 43u);
    CHECK(gpr_read(&cpu.gpr, 0) == FACTORIAL_EXPECTED_RESULT);
    CHECK(read_word(&cpu, FACTORIAL_RESULT_ADDRESS) ==
        FACTORIAL_EXPECTED_RESULT);
    CHECK(minimum_sp == 0x00EEu);
    CHECK(cpu.spr.sp == STACK_EMPTY_ADDRESS);
    CHECK(call_count == 5u);
    CHECK(return_count == 5u);
    for(uint16_t address = STACK_LOW_ADDRESS;
        address < STACK_HIGH_LIMIT;
        address = (uint16_t)(address + WORD_SIZE_BYTES)) {
        CHECK(read_word(&cpu, address) == 0u);
    }
}

int main(void) {
    test_opcode_values();
    test_mode_values();
    test_encode_decode();
    test_fetch_and_data_movement();
    test_arithmetic_and_logic_execution();
    test_branch_execution();
    test_stack_and_control_execution();
    test_factorial_program();

    if (tests_failed != 0) {
        fprintf(stderr, "%d of %d CPU checks failed.\n", tests_failed, tests_run);
        return 1;
    }

    printf("CPU: %d checks passed.\n", tests_run);
    return 0;
}
