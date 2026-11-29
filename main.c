#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

#include "cpu.h"

#define TRACE_WORDS 16
#define MAX_CLOCK_CYCLES 32

typedef struct {
    uint16_t machine_code;
    const char *assembly;
} ProgramWord;

static const ProgramWord arithmetic_program[] = {
    {0x4021u, "LDI   R0, 4"},
    {0x3121u, "LDI   R1, 3"},
    {0x1004u, "ADD   R0, R1"},
    {0x8221u, "LDI   R2, 8"},
    {0x2006u, "MUL   R0, R2"},
    /* Direct-memory operand 0xF selects word 15: byte address 15 * 2 = 0x1E. */
    {0x0F83u, "STORE [0x1E], R0"},
    {0x001Bu, "HALT"}
};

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
        ((uint16_t)memory->data[address + 1] << 8);
}

static void print_ram(const CPU *cpu) {
    puts("RAM");
    puts("Address  Hex     Binary                    ASCII");
    for(uint16_t address = 0; address < TRACE_WORDS * 2u; address += 2) {
        uint16_t word = memory_word(&cpu->memory, address);
        printf("0x%02X     0x%04X  ", address, word);
        print_binary16(word);
        printf(
            "  %c%c\n",
            printable_byte(cpu->memory.data[address]),
            printable_byte(cpu->memory.data[address + 1])
        );
    }
}

static void print_gpr(const CPU *cpu) {
    puts("GPR");
    for(unsigned index = 0; index < GPR_COUNT; index++) {
        printf("R%-2u=0x%04X%s", index, gpr_read(&cpu->gpr, index),
            index % 4u == 3u ? "\n" : "  ");
    }
}

static void print_cpu_state(
    const CPU *cpu,
    unsigned cycle,
    uint16_t fetched_address
) {
    DecodedInstruction decoded = decode_instruction(cpu->spr.ir);

    printf("\n========== CLOCK %02u ==========\n", cycle);
    printf("FETCH   address=0x%04X  IR=0x%04X  ",
        fetched_address, cpu->spr.ir);
    print_binary16(cpu->spr.ir);
    putchar('\n');
    printf("DECODE  opcode=%-5s mode=%-12s op1=%u op2=%u\n",
        opcode_name(decoded.opcode), mode_name(decoded.mode),
        decoded.operand1, decoded.operand2);
    printf("SPR     PC=0x%04X IR=0x%04X MAR=0x%04X MDR=0x%04X SP=0x%04X\n",
        cpu->spr.pc, cpu->spr.ir, cpu->spr.mar, cpu->spr.mdr, cpu->spr.sp);
    printf("FLAGS   Z=%u N=%u C=%u V=%u\n",
        cpu->spr.flags.z, cpu->spr.flags.n,
        cpu->spr.flags.c, cpu->spr.flags.v);
    print_gpr(cpu);
    print_ram(cpu);
}

static int load_program(
    CPU *cpu,
    const ProgramWord *program,
    size_t instruction_count
) {
    for(size_t index = 0; index < instruction_count; index++) {
        cpu->spr.mar = (uint16_t)(index * 2u);
        cpu->spr.mdr = program[index].machine_code;
        if(!write_memory(&cpu->memory, &cpu->spr)) {
            return 0;
        }
    }

    cpu->spr.pc = 0;
    cpu->spr.mar = 0;
    cpu->spr.mdr = 0;
    return 1;
}

static void print_program_listing(
    const ProgramWord *program,
    size_t instruction_count
) {
    puts("Assembly listing and manually encoded machine words");
    puts("Address  Machine  Binary                    Assembly");
    for(size_t index = 0; index < instruction_count; index++) {
        printf("0x%02zX     0x%04X   ", index * 2u, program[index].machine_code);
        print_binary16(program[index].machine_code);
        printf("  %s\n", program[index].assembly);
    }
}

static int run_program(CPU *cpu) {
    unsigned cycle = 0;

    while(!cpu->halted && cycle < MAX_CLOCK_CYCLES) {
        uint16_t fetched_address = cpu->spr.pc;
        execute_instruction(cpu);
        cycle++;
        print_cpu_state(cpu, cycle, fetched_address);
    }

    if(!cpu->halted) {
        fprintf(stderr, "Program did not halt within %u clock cycles.\n",
            MAX_CLOCK_CYCLES);
        return 0;
    }

    return 1;
}

int main(void) {
    CPU cpu;
    size_t instruction_count =
        sizeof(arithmetic_program) / sizeof(arithmetic_program[0]);

    init_cpu(&cpu);
    if(!load_program(&cpu, arithmetic_program, instruction_count)) {
        fputs("Unable to load the assembly program into RAM.\n", stderr);
        return 1;
    }

    puts("CMPE 220 16-bit CPU Simulator");
    puts("Example 1: Direct assembly program -- (4 + 3) * 8");
    print_program_listing(arithmetic_program, instruction_count);
    puts("\nInitial state");
    print_gpr(&cpu);
    print_ram(&cpu);

    if(!run_program(&cpu)) {
        return 1;
    }

    printf("\nRESULT  R0=%u  RAM[0x1E]=%u  expected=56\n",
        gpr_read(&cpu.gpr, 0), memory_word(&cpu.memory, 0x1E));

    return gpr_read(&cpu.gpr, 0) == 56 &&
        memory_word(&cpu.memory, 0x1E) == 56 ? 0 : 1;
}
