#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include "memory_layout.h"
#include "special_registers.h"

/** 256 bytes = 128 16-bit (2 bytes each) words */

typedef struct {
    uint8_t data[MEMORY_SIZE];
} Memory;

void init_memory(Memory *memory);

/** 
 * Read a 16-bit instruction/data from memory at the address specified by the MAR register.
 * The instruction is stored in the MDR register.
 * 
 * Returns: 
 *   1 = success, 0 = failure (e.g., invalid address)
 */
int read_memory(const Memory *memory, SpecialRegisters *registers);

/** 
 * Write a 16-bit instruction/data to memory at the address specified by the MAR register.
 * The instruction/data is read from the MDR register.
 * 
 * Returns: 
 *   1 = success, 0 = failure (e.g., invalid address)
 */
int write_memory(Memory *memory, const SpecialRegisters *registers);

void print_memory(
    const Memory *memory, 
    uint16_t start_address,
    uint16_t word_count
);

#endif // MEMORY_H
