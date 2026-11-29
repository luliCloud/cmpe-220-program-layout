#include "cpu.h"
#include "alu.h"
#include <stdint.h>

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

uint16_t encode_instruction(
    Opcode opcode,
    AddressingMode mode,
    uint8_t operand1,
    uint8_t operand2
){
    return (uint16_t)(
        ((uint16_t)opcode & 0x1Fu) |
        (((uint16_t)mode & 0x07u) << 5) |
        (((uint16_t)operand1 & 0x0Fu) << 8) |
        (((uint16_t)operand2 & 0x0Fu) << 12)
    );
}

DecodedInstruction decode_instruction(uint16_t instruction){
    DecodedInstruction decoded;
    decoded.opcode = (Opcode)(instruction & 0x1F);
    decoded.mode = (instruction >> 5) & 0x07;
    decoded.operand1 = (instruction >> 8) & 0x0F;
    decoded.operand2 = (instruction >> 12) & 0x0F;
    return decoded;
}

static int valid_word_address(uint16_t address){
    return (address % 2u) == 0u && address < MEMORY_SIZE - 1u;
}

static uint16_t direct_address(uint8_t operand){
    /*
     * The 4-bit operand is a word index (0-15), not a byte address.
     * RAM is byte-addressed and each 16-bit word occupies 2 bytes, so the
     * word index must be multiplied by 2 to get its starting byte address.
     */
    return (uint16_t)operand * 2u;
}

static uint16_t instruction_address(const DecodedInstruction *instruction){
    return (uint16_t)(((uint16_t)instruction->operand2 << 4) |
        instruction->operand1);
}

static int read_binary_operand(
    const CPU *cpu,
    const DecodedInstruction *instruction,
    uint16_t *value
){
    if(instruction->mode == MODE_REGISTER_REGISTER){
        *value = gpr_read(&cpu->gpr, instruction->operand2);
        return 1;
    }

    if(instruction->mode == MODE_REGISTER_IMMEDIATE){
        *value = instruction->operand2;
        return 1;
    }

    return 0;
}

void execute_instruction(CPU *cpu){
    if(cpu == NULL || cpu->halted){
        return;
    }

    if(!fetch_instruction(cpu)){
        return;
    }

    DecodedInstruction instruction = decode_instruction(cpu->spr.ir);
    uint16_t left;
    uint16_t right;
    uint16_t result;
    uint16_t address;

    switch(instruction.opcode){
        case MOV:
            if(instruction.mode == MODE_REGISTER_REGISTER){
                alu_mov(cpu, instruction.operand1, instruction.operand2);
            }
            break;

        case LDI:
            if(instruction.mode == MODE_REGISTER_IMMEDIATE){
                alu_ldi(cpu, instruction.operand1, instruction.operand2);
            }
            break;

        case LOAD:
            if(instruction.mode == MODE_REGISTER_DIRECT_MEMORY){
                alu_load(
                    cpu,
                    instruction.operand1,
                    direct_address(instruction.operand2)
                );
            }else if(instruction.mode == MODE_REGISTER_INDIRECT_MEMORY){
                alu_load(
                    cpu,
                    instruction.operand1,
                    gpr_read(&cpu->gpr, instruction.operand2)
                );
            }
            break;

        case STORE:
            if(instruction.mode == MODE_DIRECT_MEMORY_REGISTER){
                alu_store(
                    cpu,
                    instruction.operand2,
                    direct_address(instruction.operand1)
                );
            }else if(instruction.mode == MODE_INDIRECT_MEMORY_REGISTER){
                alu_store(
                    cpu,
                    instruction.operand2,
                    gpr_read(&cpu->gpr, instruction.operand1)
                );
            }
            break;

        case ADD:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_add(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case SUB:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_sub(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case MUL:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_mul(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case DIV:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                if(alu_div(left, right, &result, &cpu->spr.flags)){
                    gpr_write(&cpu->gpr, instruction.operand1, result);
                }else{
                    cpu->spr.flags.v = true;
                }
            }
            break;

        case MOD:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                if(alu_mod(left, right, &result, &cpu->spr.flags)){
                    gpr_write(&cpu->gpr, instruction.operand1, result);
                }else{
                    cpu->spr.flags.v = true;
                }
            }
            break;

        case OR:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_or(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case AND:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_and(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case NOT:
            if(instruction.mode == MODE_REGISTER_REGISTER){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_not(left, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case XOR:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_xor(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case SHL:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_shl(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case SHR:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_shr(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case SAR:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                result = alu_sar(left, right, &cpu->spr.flags);
                gpr_write(&cpu->gpr, instruction.operand1, result);
            }
            break;

        case CMP:
            if(read_binary_operand(cpu, &instruction, &right)){
                left = gpr_read(&cpu->gpr, instruction.operand1);
                alu_cmp(left, right, &cpu->spr.flags);
            }
            break;

        case JMP:
            if(instruction.mode == MODE_ADDRESS){
                address = instruction_address(&instruction);
                if(valid_word_address(address)){
                    alu_jmp(cpu, address);
                }
            }
            break;

        case JE:
            if(instruction.mode == MODE_ADDRESS && cpu->spr.flags.z){
                address = instruction_address(&instruction);
                if(valid_word_address(address)){
                    alu_jmp(cpu, address);
                }
            }
            break;

        case JNE:
            if(instruction.mode == MODE_ADDRESS && !cpu->spr.flags.z){
                address = instruction_address(&instruction);
                if(valid_word_address(address)){
                    alu_jmp(cpu, address);
                }
            }
            break;

        case JLT:
            if(instruction.mode == MODE_ADDRESS &&
                cpu->spr.flags.n != cpu->spr.flags.v){
                address = instruction_address(&instruction);
                if(valid_word_address(address)){
                    alu_jmp(cpu, address);
                }
            }
            break;

        case JGT:
            if(instruction.mode == MODE_ADDRESS && !cpu->spr.flags.z &&
                cpu->spr.flags.n == cpu->spr.flags.v){
                address = instruction_address(&instruction);
                if(valid_word_address(address)){
                    alu_jmp(cpu, address);
                }
            }
            break;

        case PUSH:
            if(instruction.mode == MODE_REGISTER_REGISTER){
                alu_push(cpu, instruction.operand1);
            }
            break;

        case POP:
            if(instruction.mode == MODE_REGISTER_REGISTER){
                alu_pop(cpu, instruction.operand1);
            }
            break;

        case CALL:
            if(instruction.mode == MODE_ADDRESS){
                address = instruction_address(&instruction);
                if(valid_word_address(address)){
                    alu_call(cpu, address);
                }
            }
            break;

        case RET:
            if(instruction.mode == MODE_REGISTER_REGISTER){
                alu_ret(cpu);
            }
            break;

        case NOP:
            if(instruction.mode == MODE_REGISTER_REGISTER){
                alu_nop(cpu);
            }
            break;

        case HALT:
            if(instruction.mode == MODE_REGISTER_REGISTER){
                alu_halt(cpu);
            }
            break;

        default:
            break;
    }
}
