#ifndef ALU_H
#define ALU_H

#include <stdint.h>
#include <stdbool.h>

typedef struct{
    bool n;
    bool z;
    bool c;
    bool v;
}Flags;

uint16_t alu_add(uint16_t a, uint16_t b, Flags *flags);
uint16_t alu_sub(uint16_t a, uint16_t b, Flags *flags);
void alu_cmp(uint16_t a, uint16_t b, Flags *flags);

uint16_t alu_and(uint16_t a, uint16_t b, Flags *flags);
uint16_t alu_or(uint16_t a, uint16_t b, Flags *flags);
uint16_t alu_xor(uint16_t a, uint16_t b, Flags *flags);
uint16_t alu_not(uint16_t a, Flags *flags);

uint16_t alu_mul(uint16_t a, uint16_t b, Flags *flags);
bool alu_div(uint16_t a, uint16_t b, uint16_t *result, Flags *flags);

#endif