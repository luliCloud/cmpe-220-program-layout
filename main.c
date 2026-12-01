#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

static uint16_t trace_instruction_address(
    const DecodedInstruction *instruction
) {
    return (uint16_t)(((uint16_t)instruction->operand2 << 4) |
        instruction->operand1);
}

static uint16_t trace_direct_address(uint8_t operand) {
    return (uint16_t)operand * WORD_SIZE_BYTES;
}

static uint16_t trace_binary_right(
    const CPU *before,
    const DecodedInstruction *instruction
) {
    if(instruction->mode == MODE_REGISTER_REGISTER) {
        return gpr_read(&before->gpr, instruction->operand2);
    }

    return instruction->operand2;
}

static void print_gpr_state(const CPU *cpu) {
    for(unsigned row = 0u; row < GPR_COUNT; row += 4u) {
        fputs(row == 0u ? "GPR:   " : "       ", stdout);
        for(unsigned index = row; index < row + 4u; index++) {
            printf("R%02u=0x%04X%s",
                index,
                gpr_read(&cpu->gpr, index),
                index + 1u == row + 4u ? "" : "  ");
        }
        putchar('\n');
    }
}

static void print_alu_state(
    const CPU *before,
    const CPU *after,
    const DecodedInstruction *instruction
) {
    uint16_t input_a = 0u;
    uint16_t input_b = 0u;
    uint16_t result = 0u;
    const char *result_name = "NONE";

    switch(instruction->opcode) {
        case MOV:
            input_a = gpr_read(&before->gpr, instruction->operand2);
            result = gpr_read(&after->gpr, instruction->operand1);
            result_name = "DEST";
            break;
        case LDI:
            input_b = instruction->operand2;
            result = gpr_read(&after->gpr, instruction->operand1);
            result_name = "DEST";
            break;
        case LOAD:
            input_a = instruction->mode == MODE_REGISTER_DIRECT_MEMORY
                ? trace_direct_address(instruction->operand2)
                : gpr_read(&before->gpr, instruction->operand2);
            result = gpr_read(&after->gpr, instruction->operand1);
            result_name = "LOADED";
            break;
        case STORE:
            input_a = gpr_read(&before->gpr, instruction->operand2);
            input_b = instruction->mode == MODE_DIRECT_MEMORY_REGISTER
                ? trace_direct_address(instruction->operand1)
                : gpr_read(&before->gpr, instruction->operand1);
            result = after->spr.mdr;
            result_name = "STORED";
            break;
        case ADD:
        case SUB:
        case MUL:
        case DIV:
        case MOD:
        case OR:
        case AND:
        case XOR:
        case SHL:
        case SHR:
        case SAR:
            input_a = gpr_read(&before->gpr, instruction->operand1);
            input_b = trace_binary_right(before, instruction);
            result = gpr_read(&after->gpr, instruction->operand1);
            result_name = "ALU";
            break;
        case NOT:
            input_a = gpr_read(&before->gpr, instruction->operand1);
            result = gpr_read(&after->gpr, instruction->operand1);
            result_name = "ALU";
            break;
        case CMP:
            input_a = gpr_read(&before->gpr, instruction->operand1);
            input_b = trace_binary_right(before, instruction);
            result = (uint16_t)(input_a - input_b);
            result_name = "COMPARE";
            break;
        case JMP:
        case JE:
        case JNE:
        case JLT:
        case JGT:
        case CALL:
            input_a = trace_instruction_address(instruction);
            result = after->spr.pc;
            result_name = "NEXT-PC";
            break;
        case PUSH:
            input_a = gpr_read(&before->gpr, instruction->operand1);
            result = after->spr.sp;
            result_name = "NEW-SP";
            break;
        case POP:
            input_a = before->spr.sp;
            result = gpr_read(&after->gpr, instruction->operand1);
            result_name = "POPPED";
            break;
        case RET:
            input_a = before->spr.sp;
            result = after->spr.pc;
            result_name = "RETURN-PC";
            break;
        case NOP:
            result = after->spr.pc;
            result_name = "NEXT-PC";
            break;
        case HALT:
            result = after->halted ? 1u : 0u;
            result_name = "HALTED";
            break;
        default:
            break;
    }

    printf("ALU:   OP=%-5s  A=0x%04X  B=0x%04X  %s=0x%04X\n",
        opcode_name(instruction->opcode),
        input_a,
        input_b,
        result_name,
        result);
}

static void print_cpu_state(
    unsigned cycle,
    uint16_t fetched_address,
    const CPU *before,
    const CPU *after,
    const DecodedInstruction *instruction
) {
    printf("\n---------------- CLOCK %02u ----------------\n", cycle);
    printf("FETCH:  address=0x%04X  instruction=0x%04X\n",
        fetched_address,
        after->spr.ir);
    printf("DECODE: opcode=%-5s  mode=%-12s  operand1=0x%X  operand2=0x%X\n",
        opcode_name(instruction->opcode),
        mode_name(instruction->mode),
        instruction->operand1,
        instruction->operand2);
    printf("SPR:    PC=0x%04X  IR=0x%04X  MAR=0x%04X  MDR=0x%04X  SP=0x%04X\n",
        after->spr.pc,
        after->spr.ir,
        after->spr.mar,
        after->spr.mdr,
        after->spr.sp);
    print_gpr_state(after);
    print_alu_state(before, after, instruction);
    printf("FLAGS: Z=%u  N=%u  C=%u  V=%u\n",
        after->spr.flags.z ? 1u : 0u,
        after->spr.flags.n ? 1u : 0u,
        after->spr.flags.c ? 1u : 0u,
        after->spr.flags.v ? 1u : 0u);
}

static unsigned run_factorial(CPU *cpu) {
    unsigned cycle = 0u;
    unsigned call_depth = 0u;

    puts("\nTable 2. Complete Fetch-Decode-Execute CPU clock trace");

    while(!cpu->halted && cycle < MAX_CLOCK_CYCLES) {
        CPU before;
        memcpy(&before, cpu, sizeof(before));
        uint16_t fetched_address = cpu->spr.pc;
        execute_instruction(cpu);
        cycle++;

        DecodedInstruction decoded = decode_instruction(cpu->spr.ir);
        print_cpu_state(
            cycle,
            fetched_address,
            &before,
            cpu,
            &decoded
        );

        if(decoded.opcode == CALL) {
            char title[96];
            call_depth++;
            snprintf(
                title,
                sizeof(title),
                "Memory after CALL: entered factorial(%u), depth %u",
                gpr_read(&cpu->gpr, 0),
                call_depth
            );
            print_all_segments(cpu, title);
        }else if(decoded.opcode == RET) {
            char title[112];
            snprintf(
                title,
                sizeof(title),
                "Memory after RET: result %u returned to PC 0x%04X, depth %u",
                gpr_read(&cpu->gpr, 0),
                cpu->spr.pc,
                call_depth > 0u ? call_depth - 1u : 0u
            );
            print_all_segments(cpu, title);
            if(call_depth > 0u) {
                call_depth--;
            }
        }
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
