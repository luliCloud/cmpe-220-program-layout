#ifndef CPU_H
#define CPU_H

#include "gpr.h"
#include "special_registers.h"
#include "memory.h"

typedef struct {
    GPR gpr;
    SpecialRegisters spr;
    Memory memory;
} CPU;

void init_cpu(CPU *cpu);
void execute_instruction(CPU *cpu);
int16_t fetch_instruction(CPU *cpu);

#endif // CPU_H
