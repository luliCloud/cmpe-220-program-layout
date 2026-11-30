#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

#include "cpu.h"
#include "memory_layout.h"
#include "programs/factorial_program.h"

#define MAX_CLOCK_CYCLES 128u
#define WORDS_PER_ROW 8u

static const char *opcode_name(Opcode opcode) {
    static const char *const names[] = {
        "MOV", "LDI", "LOAD", "STORE", "ADD", "SUB", "MUL", "DIV",
        "MOD", "OR", "AND", "NOT", "XOR", "SHL", "SHR", "SAR",
        "CMP", "JMP", "JE", "JNE", "JLT", "JGT", "PUSH", "POP",
        "CALL", "RET", "NOP", "HALT"
    };

    if((unsigned)opcode >= sizeof(names) / sizeof(names[0])) {
        return "INVALID";
    }

    return names[opcode];
}

static const char *mode_name(uint8_t mode) {
    static const char *const names[] = {
        "REG-REG", "REG-IMM", "REG-DIRECT", "REG-INDIRECT",
        "DIRECT-REG", "INDIRECT-REG", "ADDRESS", "RESERVED"
    };

    return names[mode & 0x07u];
}

static void print_binary16(uint16_t value) {
    for(int bit = 15; bit >= 0; bit--) {
        putchar((value & (uint16_t)(1u << bit)) != 0u ? '1' : '0');
        if(bit == 12 || bit == 8 || bit == 5) {
            putchar(' ');
        }
    }
}

static char printable_byte(uint8_t value) {
    return isprint((unsigned char)value) ? (char)value : '.';
}

static uint16_t memory_word(const Memory *memory, uint16_t address) {
    return (uint16_t)memory->data[address] |
        ((uint16_t)memory->data[address + 1u] << 8);
}

static int write_word(CPU *cpu, uint16_t address, uint16_t value) {
    cpu->spr.mar = address;
    cpu->spr.mdr = value;
    return write_memory(&cpu->memory, &cpu->spr);
}

static int load_factorial_program(CPU *cpu) {
    if(FACTORIAL_PROGRAM_COUNT * WORD_SIZE_BYTES > CODE_SIZE) {
        return 0;
    }

    for(size_t index = 0; index < FACTORIAL_PROGRAM_COUNT; index++) {
        uint16_t address = (uint16_t)(CODE_START + index * WORD_SIZE_BYTES);
        if(!write_word(cpu, address, FACTORIAL_PROGRAM[index].machine_code)) {
            return 0;
        }
    }

    if(!write_word(cpu, FACTORIAL_INPUT_ADDRESS, FACTORIAL_INPUT) ||
        !write_word(cpu, FACTORIAL_RESULT_ADDRESS, 0u)) {
        return 0;
    }

    cpu->spr.pc = CODE_START;
    cpu->spr.mar = 0u;
    cpu->spr.mdr = 0u;
    return 1;
}

static void print_program_listing(void) {
    puts("\nTable 1. Recursive factorial ISA translation");
    puts("Address  Machine  Binary                    Assembly");

    for(size_t index = 0; index < FACTORIAL_PROGRAM_COUNT; index++) {
        uint16_t address = (uint16_t)(CODE_START + index * WORD_SIZE_BYTES);
        printf("0x%04X   0x%04X   ",
            address, FACTORIAL_PROGRAM[index].machine_code);
        print_binary16(FACTORIAL_PROGRAM[index].machine_code);
        printf("  %s\n", FACTORIAL_PROGRAM[index].assembly);
    }
}

static void print_segment(
    const CPU *cpu,
    const char *name,
    uint16_t start,
    uint16_t limit
) {
    printf("\n%-5s  0x%04X-0x%04X\n", name, start, limit - 1u);

    for(uint16_t row = start; row < limit;
        row = (uint16_t)(row + WORDS_PER_ROW * WORD_SIZE_BYTES)) {
        printf("0x%04X:", row);

        uint16_t row_limit = (uint16_t)(row + WORDS_PER_ROW * WORD_SIZE_BYTES);
        if(row_limit > limit) {
            row_limit = limit;
        }

        for(uint16_t address = row; address < row_limit;
            address = (uint16_t)(address + WORD_SIZE_BYTES)) {
            printf(" %04X", memory_word(&cpu->memory, address));
        }

        fputs("  |", stdout);
        for(uint16_t address = row; address < row_limit; address++) {
            putchar(printable_byte(cpu->memory.data[address]));
        }
        puts("|");
    }
}

static void print_all_segments(const CPU *cpu, const char *title) {
    printf("\n============================================================\n%s\n", title);
    print_segment(cpu, "CODE", CODE_START, CODE_LIMIT);
    print_segment(cpu, "DATA", DATA_START, DATA_LIMIT);
    print_segment(cpu, "HEAP", HEAP_START, HEAP_LIMIT);
    print_segment(cpu, "STACK", STACK_LOW_ADDRESS, STACK_HIGH_LIMIT);
}

static unsigned run_factorial(CPU *cpu) {
    unsigned cycle = 0u;

    puts("\nTable 2. Fetch-Decode-Execute clock trace");
    puts("Clock  Fetch   IR      Decode          PC      SP      R0      R1");

    while(!cpu->halted && cycle < MAX_CLOCK_CYCLES) {
        uint16_t fetched_address = cpu->spr.pc;
        execute_instruction(cpu);
        cycle++;

        DecodedInstruction decoded = decode_instruction(cpu->spr.ir);
        printf("%5u  0x%04X  0x%04X  %-5s %-12s 0x%04X  0x%04X  0x%04X  0x%04X\n",
            cycle,
            fetched_address,
            cpu->spr.ir,
            opcode_name(decoded.opcode),
            mode_name(decoded.mode),
            cpu->spr.pc,
            cpu->spr.sp,
            gpr_read(&cpu->gpr, 0),
            gpr_read(&cpu->gpr, 1));
    }

    return cycle;
}

int main(void) {
    CPU cpu;
    init_cpu(&cpu);

    if(!load_factorial_program(&cpu)) {
        fputs("Unable to load recursive factorial into RAM.\n", stderr);
        return 1;
    }

    puts("CMPE 220 Program Layout & Execution Simulator");
    puts("Program: recursive factorial(5)");
    puts("Layout: CODE 0x0000-0x007F | DATA 0x0080-0x009F | "
         "HEAP 0x00A0-0x00BF | STACK 0x00C0-0x00FF");
    print_program_listing();
    print_all_segments(&cpu, "Initial four-segment memory state");

    unsigned cycles = run_factorial(&cpu);
    print_all_segments(&cpu, "Final four-segment memory state");

    uint16_t result = memory_word(&cpu.memory, FACTORIAL_RESULT_ADDRESS);
    printf("\nRESULT  factorial(%u)=%u  R0=%u  cycles=%u  final SP=0x%04X\n",
        FACTORIAL_INPUT,
        result,
        gpr_read(&cpu.gpr, 0),
        cycles,
        cpu.spr.sp);

    return cpu.halted && result == FACTORIAL_EXPECTED_RESULT &&
        gpr_read(&cpu.gpr, 0) == FACTORIAL_EXPECTED_RESULT &&
        cpu.spr.sp == STACK_EMPTY_ADDRESS
        ? 0
        : 1;
}
