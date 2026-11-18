#ifndef SPECIAL_REGISTERS_H
#define SPECIAL_REGISTERS_H

#include <stddef.h>
#include <stdint.h>

#include "flags.h"

typedef struct {
    uint16_t pc; // Program counter
    uint16_t ir; // Currently executing instruction
    uint16_t mar; // Address of the memory location to read or write
    uint16_t mdr; // Data read from memory or waiting to be written
    uint16_t sp; // Stack pointer. Empty at the end of memory and grows down

    Flags flags;
} SpecialRegisters;

void init_special_registers(SpecialRegisters *registers);

#endif // SPECIAL_REGISTERS_H
