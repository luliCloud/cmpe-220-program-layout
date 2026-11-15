#include "special_registeres.h"

void init_special_registers(SpecialRegisters *registers) {
    registers->pc = 0;
    registers->ir = 0;
    registers->mar = 0;
    registers->mdr = 0;

    // Initialize flags
    registers->zero = 0;
    registers->negative = 0;
    registers->carry = 0;
    registers->overflow = 0;
}