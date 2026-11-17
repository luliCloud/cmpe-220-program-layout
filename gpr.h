#ifndef GPR_H
#define GPR_H

#include <stdint.h>
#include <stddef.h>

#define GPR_COUNT 16

typedef struct{
    uint16_t values[GPR_COUNT];
}GPR;

void init_gpr(GPR *gpr);
uint16_t gpr_read(const GPR *gpr, unsigned index);
void gpr_write(GPR *gpr, unsigned index, uint16_t value);

#endif
