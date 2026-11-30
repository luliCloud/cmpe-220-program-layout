#ifndef FACTORIAL_PROGRAM_H
#define FACTORIAL_PROGRAM_H

#include <stddef.h>
#include <stdint.h>

#include "memory_layout.h"

#define FACTORIAL_INPUT 5u
#define FACTORIAL_EXPECTED_RESULT 120u
#define FACTORIAL_INPUT_ADDRESS DATA_START
#define FACTORIAL_RESULT_ADDRESS (DATA_START + WORD_SIZE_BYTES)
#define FACTORIAL_ENTRY_ADDRESS 0x0010u
#define FACTORIAL_MAIN_RETURN_ADDRESS 0x000Au
#define FACTORIAL_RECURSIVE_RETURN_ADDRESS 0x001Cu

typedef struct {
    uint16_t machine_code;
    const char *assembly;
} ProgramInstruction;

extern const ProgramInstruction FACTORIAL_PROGRAM[];
extern const size_t FACTORIAL_PROGRAM_COUNT;

#endif // FACTORIAL_PROGRAM_H
