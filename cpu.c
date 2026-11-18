#include "cpu.h"

void init_cpu(CPU *cpu){
    if(cpu == NULL){
        return;
    }

    init_gpr(&cpu->gpr);
    init_special_registers(&cpu->spr);
    init_memory(&cpu->memory);
    cpu->halted = false;
}

void execute_instruction(CPU *cpu){
    cpu -> spr.mar = cpu -> spr.pc;
    read_memory(&cpu->memory, &cpu->spr);

    cpu -> spr.ir = cpu -> spr.mdr;

    cpu -> spr.pc += 2;
}

int16_t fetch_instruction(CPU *cpu){
    if (cpu == NULL){
        return 0;
    }

    cpu -> spr.mar = cpu -> spr.pc;

    if(!read_memory(&cpu->memory, &cpu->spr)){
        return 0;
    }

    cpu -> spr.ir = cpu -> spr.mdr;
    cpu -> spr.pc += 2;

    return 1;
}
