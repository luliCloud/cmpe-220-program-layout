#include "cpu.h"
#include "alu.h"
#include <stdint.h>
#include <stdio.h>

void init_cpu(CPU *cpu){
    if(cpu == NULL){
        return;
    }

    init_gpr(&cpu->gpr);
    init_special_registers(&cpu->spr);
    init_memory(&cpu->memory);
    cpu->halted = false;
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

DecodedInstruction decode_instruction(uint16_t instruction){
    DecodedInstruction decoded;
    decoded.opcode = instruction & 0x1F;
    decoded.mode = (instruction >> 5) & 0x07;
    decoded.operand1 = (instruction >> 8) & 0x0F;
    decoded.operand2 = (instruction >> 12) & 0x0F;
    return decoded;
}

void execute_instruction(CPU *cpu){
    if (cpu == NULL){
        return;
    }
    if(!fetch_instruction(cpu)){
        return;
    }

    DecodedInstruction instruction = decode_instruction(cpu -> spr.ir);

    switch(instruction.opcode){
        case MOV: {
            uint16_t value = gpr_read(&cpu->gpr, instruction.operand2);
            gpr_write(&cpu->gpr, instruction.operand1, value);
            break;
        }
        case ADD: {
            uint16_t a = gpr_read(&cpu->gpr, instruction.operand1);
            uint16_t b = gpr_read(&cpu->gpr, instruction.operand2);
            uint16_t result = alu_add(a, b, &cpu->spr.flags);
            gpr_write(&cpu->gpr, instruction.operand1, result);
            break;
        }
        case SUB:{
            uint16_t a = gpr_read(&cpu->gpr, instruction.operand1);
            uint16_t b = gpr_read(&cpu->gpr, instruction.operand2);
            uint16_t result = alu_sub(a, b, &cpu->spr.flags);
            gpr_write(&cpu->gpr, instruction.operand1, result);
            break;
        }
        case MUL: {
            uint16_t a = gpr_read(&cpu->gpr, instruction.operand1);
            uint16_t b = gpr_read(&cpu->gpr, instruction.operand2);
            uint16_t result = alu_mul(a, b, &cpu->spr.flags);
            gpr_write(&cpu->gpr, instruction.operand1, result);
            break;
        }
        case DIV: {
            uint16_t a = gpr_read(&cpu->gpr, instruction.operand1);
            uint16_t b = gpr_read(&cpu->gpr, instruction.operand2);
            uint16_t result;
            bool success = alu_div(a, b, &result, &cpu->spr.flags);
            if(success){
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            else{
                cpu->spr.flags.v = 1;
            }
            break;
        }
        case OR: {
            uint16_t a = gpr_read(&cpu->gpr, instruction.operand1);
            uint16_t b = gpr_read(&cpu->gpr, instruction.operand2);
            uint16_t result = alu_or(a, b, &cpu->spr.flags);
            gpr_write(&cpu->gpr, instruction.operand1, result);
            break;
        }
        case AND: {
            uint16_t a = gpr_read(&cpu->gpr, instruction.operand1);
            uint16_t b = gpr_read(&cpu->gpr, instruction.operand2);
            uint16_t result = alu_and(a, b, &cpu->spr.flags);
            gpr_write(&cpu->gpr, instruction.operand1, result);
            break;
        }
        case NOT: {
            uint16_t a = gpr_read(&cpu->gpr, instruction.operand1);
            uint16_t result = alu_not(a, &cpu->spr.flags);
            gpr_write(&cpu->gpr, instruction.operand1, result);
            break;
        }
        case XOR: {
            uint16_t a = gpr_read(&cpu->gpr, instruction.operand1);
            uint16_t b = gpr_read(&cpu->gpr, instruction.operand2);
            uint16_t result = alu_xor(a, b, &cpu->spr.flags);
            gpr_write(&cpu->gpr, instruction.operand1, result);
            break;
        }
        case JMP: {
            uint16_t target = ((uint16_t)instruction.operand2 << 4) | instruction.operand1;
            if(target % 2 == 0 || target >= MEMORY_SIZE - 1){
                printf("Invalid jump target: %u\n", target);
                break;
            }
            cpu->spr.pc = target;
            break;
        }
        case JE:
        break;
        case JNE:
        break;
        case JLT:
        break;
        case JGT:
        break;
        case CMP:
        break;
        case HALT:
        break;
        case LOAD:
        break;
        case STORE:
        break;
        default:
        break;
    }
}