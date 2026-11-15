#ifndef SPECIAL_REGISTERS_H
#define SPECIAL_REGISTERS_H

#include <stdint.h>

typedef struct {
    uint16_t pc; // program counter
    uint16_t ir; // Instruction register - currently executing instruction
    uint16_t mar; // Memory address register - address of the memory location to read/write
    uint16_t mdr; // Memory data register - holds the data to write to memory or the data read from memory

    // flags
    int zero;
    int negative;
    int carry;
    int overflow;
} SpecialRegisters;

void init_special_registers(SpecialRegisters *registers);

#endif // SPECIAL_REGISTERS_H