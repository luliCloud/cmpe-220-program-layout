#include "gpr.h"
#include <assert.h>

uint16_t gpr_read(const GPR *gpr, unsigned index){
    assert(index < 16);
    return gpr -> values[index];
}

void gpr_write(GPR *gpr, unsigned index, uint16_t value){
    assert(index < 16);
    gpr -> values[index] = value;
}