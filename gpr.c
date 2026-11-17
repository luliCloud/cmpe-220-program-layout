#include "gpr.h"
#include <assert.h>

void init_gpr(GPR *gpr){
    if(gpr == NULL){
        return;
    }

    for(unsigned i = 0; i < GPR_COUNT; i++){
        gpr -> values[i] = 0;
    }
}

uint16_t gpr_read(const GPR *gpr, unsigned index){
    assert(index < GPR_COUNT);
    return gpr -> values[index];
}

void gpr_write(GPR *gpr, unsigned index, uint16_t value){
    assert(index < GPR_COUNT);
    gpr -> values[index] = value;
}
