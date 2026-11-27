#ifndef CPU_H
#define CPU_H

#include <stdbool.h>
#include <stdint.h>

#include "gpr.h"
#include "special_registers.h"
#include "memory.h"
#include "opcode.h"

typedef struct CPU {
    GPR gpr;
    SpecialRegisters spr;
    Memory memory;
    bool halted;
} CPU;

typedef struct {
    Opcode opcode;
    uint8_t mode;
    uint8_t operand1;
    uint8_t operand2;
} DecodedInstruction;

void init_cpu(CPU *cpu);
void execute_instruction(CPU *cpu);
int16_t fetch_instruction(CPU *cpu);
uint16_t encode_instruction(
    Opcode opcode,
    AddressingMode mode,
    uint8_t operand1,
    uint8_t operand2
);
DecodedInstruction decode_instruction(uint16_t instruction);

#endif // CPU_H
