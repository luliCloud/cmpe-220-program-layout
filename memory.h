#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include "memory_layout.h"
#include "special_registers.h"

/* Byte-addressed RAM with aligned, little-endian 16-bit words. */
typedef struct {
    uint8_t data[MEMORY_SIZE];
} Memory;

void init_memory(Memory *memory);

/* Read RAM[MAR] into MDR. Returns 0 for an invalid word address. */
int read_memory(const Memory *memory, SpecialRegisters *registers);

/* Write MDR to RAM[MAR]. Returns 0 for an invalid word address. */
int write_memory(Memory *memory, const SpecialRegisters *registers);

void print_memory(
    const Memory *memory, 
    uint16_t start_address,
    uint16_t word_count
);

#endif // MEMORY_H
