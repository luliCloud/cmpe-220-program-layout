#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

#include "cpu.h"

#define TRACE_WORDS 16
#define MAX_CLOCK_CYCLES 64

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

static const ProgramWord factorial_program[] = {
    {0x1021u, "LDI   R0, 1"},
    {0x5121u, "LDI   R1, 5"},
    {0x1130u, "CMP   R1, 1"},
    {0x0ED2u, "JE    0x0E"},
    {0x1006u, "MUL   R0, R1"},
    {0x1125u, "SUB   R1, 1"},
    /* Return to the loop condition (CMP) at byte address 0x04. */
    {0x04D1u, "JMP   0x04"},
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

static int is_binary_alu_opcode(Opcode opcode) {
    return (opcode >= ADD && opcode <= AND) ||
        (opcode >= XOR && opcode <= CMP);
}

static uint16_t second_alu_operand(
    const CPU *cpu,
    const DecodedInstruction *decoded
) {
    if(decoded->mode == MODE_REGISTER_REGISTER) {
        return gpr_read(&cpu->gpr, decoded->operand2);
    }

    return decoded->operand2;
}

static void print_alu_trace(
    const CPU *before,
    const CPU *after,
    const DecodedInstruction *decoded
) {
    if(is_binary_alu_opcode(decoded->opcode)) {
        uint16_t input_a = gpr_read(&before->gpr, decoded->operand1);
        uint16_t input_b = second_alu_operand(before, decoded);
        uint16_t result = decoded->opcode == CMP
            ? (uint16_t)(input_a - input_b)
            : gpr_read(&after->gpr, decoded->operand1);

        printf("ALU     operation=%-3s inputA=0x%04X inputB=0x%04X result=0x%04X\n",
            opcode_name(decoded->opcode), input_a, input_b, result);
        return;
    }

    if(decoded->opcode == NOT) {
        printf("ALU     operation=NOT inputA=0x%04X result=0x%04X\n",
            gpr_read(&before->gpr, decoded->operand1),
            gpr_read(&after->gpr, decoded->operand1));
        return;
    }

    puts("ALU     not used by this instruction");
}

static void print_cpu_state(
    const CPU *before,
    const CPU *after,
    unsigned cycle,
    uint16_t fetched_address
) {
    DecodedInstruction decoded = decode_instruction(after->spr.ir);

    printf("\n========== CLOCK %02u ==========\n", cycle);
    printf("FETCH   address=0x%04X  IR=0x%04X  ",
        fetched_address, after->spr.ir);
    print_binary16(after->spr.ir);
    putchar('\n');
    printf("DECODE  opcode=%-5s mode=%-12s op1=%u op2=%u\n",
        opcode_name(decoded.opcode), mode_name(decoded.mode),
        decoded.operand1, decoded.operand2);
    print_alu_trace(before, after, &decoded);
    printf("SPR     PC=0x%04X IR=0x%04X MAR=0x%04X MDR=0x%04X SP=0x%04X\n",
        after->spr.pc, after->spr.ir, after->spr.mar,
        after->spr.mdr, after->spr.sp);
    printf("FLAGS   Z=%u N=%u C=%u V=%u\n",
        after->spr.flags.z, after->spr.flags.n,
        after->spr.flags.c, after->spr.flags.v);
    print_gpr(after);
    print_ram(after);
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
        CPU before = *cpu;
        execute_instruction(cpu);
        cycle++;
        print_cpu_state(&before, cpu, cycle, fetched_address);
    }

    if(!cpu->halted) {
        fprintf(stderr, "Program did not halt within %u clock cycles.\n",
            MAX_CLOCK_CYCLES);
        return 0;
    }

    return 1;
}

static int run_example(
    const char *title,
    const ProgramWord *program,
    size_t instruction_count,
    uint16_t expected
) {
    CPU cpu;

    init_cpu(&cpu);
    if(!load_program(&cpu, program, instruction_count)) {
        fputs("Unable to load the program into RAM.\n", stderr);
        return 0;
    }

    printf("\n============================================================\n");
    puts(title);
    print_program_listing(program, instruction_count);
    puts("\nInitial state");
    print_gpr(&cpu);
    print_ram(&cpu);

    if(!run_program(&cpu)) {
        return 0;
    }

    printf("\nRESULT  R0=%u  RAM[0x1E]=%u  expected=%u\n",
        gpr_read(&cpu.gpr, 0), memory_word(&cpu.memory, 0x1E), expected);

    return gpr_read(&cpu.gpr, 0) == expected &&
        memory_word(&cpu.memory, 0x1E) == expected;
}

int main(void) {
    size_t arithmetic_count =
        sizeof(arithmetic_program) / sizeof(arithmetic_program[0]);
    size_t factorial_count =
        sizeof(factorial_program) / sizeof(factorial_program[0]);

    puts("CMPE 220 16-bit CPU Simulator");

    if(!run_example(
        "Example 1: Direct assembly program -- (4 + 3) * 8",
        arithmetic_program,
        arithmetic_count,
        56
    )) {
        return 1;
    }

    if(!run_example(
        "Example 2: C-to-assembly program -- factorial(5)",
        factorial_program,
        factorial_count,
        120
    )) {
        return 1;
    }

    return 0;
}
