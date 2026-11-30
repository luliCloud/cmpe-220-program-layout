#ifndef ALU_H
#define ALU_H

#include <stdbool.h>
#include <stdint.h>

#include "flags.h"

uint16_t alu_add(uint16_t a, uint16_t b, Flags *flags);
uint16_t alu_sub(uint16_t a, uint16_t b, Flags *flags);
void alu_cmp(uint16_t a, uint16_t b, Flags *flags);

uint16_t alu_and(uint16_t a, uint16_t b, Flags *flags);
uint16_t alu_or(uint16_t a, uint16_t b, Flags *flags);
uint16_t alu_xor(uint16_t a, uint16_t b, Flags *flags);
uint16_t alu_not(uint16_t a, Flags *flags);

uint16_t alu_mul(uint16_t a, uint16_t b, Flags *flags);
bool alu_div(uint16_t a, uint16_t b, uint16_t *result, Flags *flags);
bool alu_mod(uint16_t a, uint16_t b, uint16_t *result, Flags *flags);

uint16_t alu_inc(uint16_t value, Flags *flags);
uint16_t alu_dec(uint16_t value, Flags *flags);
uint16_t alu_neg(uint16_t value, Flags *flags);

/**
 * Shift value by count. A count of 0 keeps the value and clears C and V.
 * A count of 16 or more shifts every bit out. C receives the last bit
 * shifted out. SAR fills vacated bits with the original sign bit.
 */
uint16_t alu_shl(uint16_t value, uint16_t count, Flags *flags);
uint16_t alu_shr(uint16_t value, uint16_t count, Flags *flags);
uint16_t alu_sar(uint16_t value, uint16_t count, Flags *flags);

/**
 * Data movement, memory, stack, and control. These use CPU state and do not
 * change the flags. Register indexes are R0-R15.
 *
 * LOAD and STORE move one little-endian word at an even address. They return
 * 0 when the register or address is invalid, and leave the CPU unchanged.
 *
 * The stack pointer starts at 0x0100 and grows downward within 0x00C0-0x00FF.
 * PUSH and CALL fail before they can overwrite the heap segment. POP and RET
 * fail when the stack is empty.
 * CALL pushes the current program counter, then sets PC to address.
 * HALT sets the halted flag. NOP changes nothing.
 */
struct CPU;

int alu_mov(struct CPU *cpu, unsigned dst, unsigned src);
int alu_ldi(struct CPU *cpu, unsigned dst, uint16_t immediate);
int alu_load(struct CPU *cpu, unsigned dst, uint16_t address);
int alu_store(struct CPU *cpu, unsigned src, uint16_t address);

int alu_jmp(struct CPU *cpu, uint16_t address);
int alu_push(struct CPU *cpu, unsigned index);
int alu_pop(struct CPU *cpu, unsigned index);
int alu_call(struct CPU *cpu, uint16_t address);
int alu_ret(struct CPU *cpu);
void alu_nop(struct CPU *cpu);
void alu_halt(struct CPU *cpu);

#endif
