#include "special_registers.h"

void init_special_registers(SpecialRegisters *registers) {
    if (registers == NULL) {
        return;
    }

    registers->pc = 0;
    registers->ir = 0;
    registers->mar = 0;
    registers->mdr = 0;

    registers->flags.n = false;
    registers->flags.z = false;
    registers->flags.c = false;
    registers->flags.v = false;
}
