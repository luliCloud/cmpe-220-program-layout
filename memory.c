#include <string.h>
#include <stdio.h>
#include "memory.h"

static int is_valid_address(uint16_t address) {
    if (address % WORD_SIZE_BYTES != 0) {
        return 0;
    }

    if (address > MEMORY_SIZE - WORD_SIZE_BYTES) {
        return 0;
    }

    return 1;
}

void init_memory(Memory *memory) {
    if (memory == NULL) {
        return;
    }

    memset(memory->data, 0, sizeof(memory->data));
}

int read_memory(const Memory *memory, SpecialRegisters *registers) {
    if (memory == NULL || registers == NULL) {
        return 0;
    }

    uint16_t address = registers->mar;

    if (!is_valid_address(address)) {
        return 0;
    }

    registers->mdr = (uint16_t)memory->data[address] |
        ((uint16_t)memory->data[address + 1] << 8);

    return 1;
}

int write_memory(Memory *memory, const SpecialRegisters *registers) {
    if (memory == NULL || registers == NULL) {
        return 0;
    }

    uint16_t address = registers->mar;
    uint16_t value = registers->mdr;

    if (!is_valid_address(address)) {
        return 0;
    }

    memory->data[address] = value & 0xFF;
    memory->data[address + 1] = value >> 8;

    return 1;
}

void print_memory(
    const Memory *memory, 
    uint16_t start_address, 
    uint16_t word_count
) {
    if (memory == NULL) {
        printf("Memory is unavailable.\n");
        return;
    }

    if (!is_valid_address(start_address)) {
        printf("Invalid start address: 0x%04X\n", start_address);
        return;
    }

    if (word_count == 0) {
        printf("Memory contents: empty\n");
        return;
    }

    uint16_t available_words = (uint16_t)(
        (MEMORY_SIZE - start_address) / WORD_SIZE_BYTES
    );
    uint16_t words_to_print = word_count;

    if (words_to_print > available_words) {
        words_to_print = available_words;
    }

    uint16_t end_address = (uint16_t)(
        start_address + words_to_print * WORD_SIZE_BYTES
    );

    printf("Memory contents from 0x%04X to 0x%04X:\n", start_address, end_address - 1);
    for (uint16_t address = start_address; address < end_address;
        address += WORD_SIZE_BYTES) {
        uint16_t value =
            (uint16_t)memory->data[address] |
            ((uint16_t)memory->data[address + 1] << 8);
        printf("0x%04X: 0x%04X\n", address, value);
    }
}
