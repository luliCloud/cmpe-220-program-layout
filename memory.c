#include <string.h>
#include <stdio.h>
#include "memory.h"

/** determine if an address is valid */
static int is_valid_address(uint16_t address) {
    /** A valid address should begin at an even byte offset */
    if (address % 2 != 0) {
        return 0; // Invalid address
    }

    if (address >= MEMORY_SIZE - 1) {
        return 0; // Invalid address
    }

    return 1; // Valid address
}

/** initialize the memory */
void init_memory(Memory *memory) {
    memset(memory->data, 0, sizeof(memory->data));
}

/** read a 16-bit value from memory */
int read_memory(const Memory *memory, SpecialRegisters *registers) {
    uint16_t address = registers->mar;

    if (!is_valid_address(address)) {
        return 0; // Invalid address
    }

    // Read the 16-bit value from memory by combining two consecutive bytes in 
    // little indian format
    // e.g., if the address is 0x0002, then the value at 0x0002 is the low byte and the value at 0x0003 is the high byte
    registers->mdr = 
                    (uint16_t)memory->data[address] |
                    ((uint16_t)memory->data[address + 1] << 8);

    return 1;
}

/** write a 16-bit value to memory */
int write_memory(Memory *memory, const SpecialRegisters *registers) {
    uint16_t address = registers->mar;
    uint16_t value = registers->mdr;

    if (!is_valid_address(address)) {
        return 0; // Invalid address
    }

    // Write the 16-bit value to memory in little indian format
    // e.g., if the address is 0x0002, then the value at 0x0002 is the low byte and the value at 0x0003 is the high byte
    memory->data[address] = value & 0xFF;
    memory->data[address + 1] = value >> 8;

    return 1;
}

/** print the contents of memory */
void print_memory(
    const Memory *memory, 
    uint16_t start_address, 
    uint16_t word_count
) {
    if (!is_valid_address(start_address)) {
        printf("Invalid start address: 0x%04X\n", start_address);
        return;
    }   
    
    uint16_t address;
    uint16_t value;
    uint16_t end_address;

    end_address = start_address + (word_count * 2);

    printf("Memory contents from 0x%04X to 0x%04X:\n", start_address, end_address - 1);
    for (address = start_address; address < end_address && address < MEMORY_SIZE - 1; address += 2) {
        value = 
            (uint16_t)memory->data[address] |
            ((uint16_t)memory->data[address + 1] << 8);
        printf("0x%04X: 0x%04X\n", address, value);
    }
}