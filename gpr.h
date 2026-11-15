#ifndef GPR_H
#define GPR_H

#include <stdint.h>

typedef struct{
    uint16_t values[16];
}GPR;

uint16_t gpr_read(const GPR *gpr, unsigned index);
void gpr_write(GPR *gpr, unsigned index, uint16_t value);

#endif