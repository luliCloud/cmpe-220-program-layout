#include "alu.h"
#include "cpu.h"
#include "memory_layout.h"

uint16_t alu_add(uint16_t a, uint16_t b, Flags *flags){
    uint32_t sum = (uint32_t)a + (uint32_t)b;
    uint16_t result = (uint16_t)sum;

    flags -> z = (result == 0);
    flags -> c = (sum > 65535u);
    flags -> n = (result & 0x8000u) != 0;

    bool a_negative = (a & 0x8000u) != 0;
    bool b_negative = (b & 0x8000u) != 0;

    flags -> v = (a_negative == b_negative) && (flags -> n != a_negative);

    return result;
}

uint16_t alu_sub(uint16_t a, uint16_t b, Flags *flags){
    uint16_t result = (uint16_t)((uint32_t)a - (uint32_t)b);

    flags -> z = (result == 0);
    flags -> c = (a >= b);
    flags -> n = (result & 0x8000u) != 0;

    bool a_negative = (a & 0x8000u) != 0;
    bool b_negative = (b & 0x8000u) != 0;

    flags -> v = (a_negative != b_negative) && (flags -> n != a_negative);

    return result;
}

void alu_cmp(uint16_t a, uint16_t b, Flags *flags){
    alu_sub(a, b, flags);
} 

static void update_logic_flags(uint16_t result, Flags *flags){
    flags -> z = (result == 0);
    flags -> n = (result & 0x8000u) != 00;
    flags -> c = false;
    flags -> v = false;
}

uint16_t alu_and(uint16_t a, uint16_t b, Flags *flags){
    uint16_t result = (uint16_t)(a & b);
    update_logic_flags(result, flags);
    return result;
}

uint16_t alu_or(uint16_t a, uint16_t b, Flags *flags){
    uint16_t result = (uint16_t)(a | b);
    update_logic_flags(result, flags);
    return result;
}

uint16_t alu_xor(uint16_t a, uint16_t b, Flags *flags){
    uint16_t result = (uint16_t)(a ^ b);
    update_logic_flags(result, flags);
    return result;
}

uint16_t alu_not(uint16_t a, Flags *flags){
    uint16_t result = (uint16_t)(~a);
    update_logic_flags(result, flags);
    return result;
}

uint16_t alu_mul(uint16_t a, uint16_t b, Flags *flags){
    uint32_t product = (uint32_t)(a) * (uint32_t)b;
    uint16_t result = (uint16_t)product;

    flags -> z = (result == 0);
    flags -> n = (result & 0x8000u) != 0;
    flags -> c = (product > 65535u);

    int32_t signed_a = a;
    int32_t signed_b = b;

    if (signed_a >= 32768){
        signed_a -= 65536;
    }
    if (signed_b >= 32768){
        signed_b -= 65536;
    }

    int32_t signed_product = signed_a * signed_b;
    flags -> v = (signed_product < -32768) || (signed_product > 32767);

    return result;
}

bool alu_div(uint16_t a, uint16_t b, uint16_t *result, Flags *flags){
    if(b == 0){return false;}

    *result = (uint16_t)(a / b);

    flags->z = (*result == 0);
    flags->n = (*result & 0x8000u) != 0;
    flags->c = false;
    flags->v = false;

    return true;
}

bool alu_mod(uint16_t a, uint16_t b, uint16_t *result, Flags *flags){
    if(b == 0){return false;}

    *result = (uint16_t)(a % b);

    flags -> z = (*result == 0);
    flags -> n = (*result & 0x8000u) != 0;
    flags -> c = false;
    flags -> v = false;

    return true;
}

uint16_t alu_inc(uint16_t value, Flags *flags){
    return alu_add(value, 1, flags);
}

uint16_t alu_dec(uint16_t value, Flags *flags){
    return alu_sub(value, 1, flags);
}

uint16_t alu_neg(uint16_t value, Flags *flags){
    return alu_sub(0, value, flags);
}

uint16_t alu_shl(uint16_t value, uint16_t count, Flags *flags){
    if(count == 0){
        update_logic_flags(value, flags);
        return value;
    }

    if(count > 16){
        update_logic_flags(0, flags);
        return 0;
    }

    if(count == 16){
        flags -> z = true;
        flags -> n = false;
        flags -> c = (value & 1u) != 0;
        flags -> v = false;
        return 0;
    }

    uint16_t result = (uint16_t)(value << count);
    update_logic_flags(result, flags);
    flags -> c = ((value >> (16 - count)) & 1u) != 0;
    return result;
}

uint16_t alu_shr(uint16_t value, uint16_t count, Flags *flags){
    if(count == 0){
        update_logic_flags(value, flags);
        return value;
    }

    if(count > 16){
        update_logic_flags(0, flags);
        return 0;
    }

    if(count == 16){
        flags -> z = true;
        flags -> n = false;
        flags -> c = (value & 0x8000u) != 0;
        flags -> v = false;
        return 0;
    }

    uint16_t result = (uint16_t)(value >> count);
    update_logic_flags(result, flags);
    flags -> c = ((value >> (count - 1)) & 1u) != 0;
    return result;
}

uint16_t alu_sar(uint16_t value, uint16_t count, Flags *flags){
    bool sign = (value & 0x8000u) != 0;

    if(count == 0){
        update_logic_flags(value, flags);
        return value;
    }

    if(count >= 16){
        uint16_t result = sign ? 0xFFFFu : 0;
        flags -> z = (result == 0);
        flags -> n = sign;
        flags -> c = sign;
        flags -> v = false;
        return result;
    }

    uint16_t result = (uint16_t)(value >> count);
    if(sign){
        uint16_t mask = (uint16_t)(0xFFFFu << (16 - count));
        result = (uint16_t)(result | mask);
    }

    update_logic_flags(result, flags);
    flags -> c = ((value >> (count - 1)) & 1u) != 0;
    return result;
}

static int valid_register(unsigned index){
    return index < GPR_COUNT;
}

int alu_mov(CPU *cpu, unsigned dst, unsigned src){
    if(cpu == NULL || !valid_register(dst) || !valid_register(src)){
        return 0;
    }

    gpr_write(&cpu -> gpr, dst, gpr_read(&cpu -> gpr, src));
    return 1;
}

int alu_ldi(CPU *cpu, unsigned dst, uint16_t immediate){
    if(cpu == NULL || !valid_register(dst)){
        return 0;
    }

    gpr_write(&cpu -> gpr, dst, immediate);
    return 1;
}

int alu_load(CPU *cpu, unsigned dst, uint16_t address){
    if(cpu == NULL || !valid_register(dst)){
        return 0;
    }

    uint16_t saved_mar = cpu -> spr.mar;
    uint16_t saved_mdr = cpu -> spr.mdr;
    cpu -> spr.mar = address;

    if(!read_memory(&cpu -> memory, &cpu -> spr)){
        cpu -> spr.mar = saved_mar;
        cpu -> spr.mdr = saved_mdr;
        return 0;
    }

    gpr_write(&cpu -> gpr, dst, cpu -> spr.mdr);
    return 1;
}

int alu_store(CPU *cpu, unsigned src, uint16_t address){
    if(cpu == NULL || !valid_register(src)){
        return 0;
    }

    uint16_t saved_mar = cpu -> spr.mar;
    uint16_t saved_mdr = cpu -> spr.mdr;
    cpu -> spr.mar = address;
    cpu -> spr.mdr = gpr_read(&cpu -> gpr, src);

    if(!write_memory(&cpu -> memory, &cpu -> spr)){
        cpu -> spr.mar = saved_mar;
        cpu -> spr.mdr = saved_mdr;
        return 0;
    }

    return 1;
}

int alu_jmp(CPU *cpu, uint16_t address){
    if(cpu == NULL){
        return 0;
    }

    cpu -> spr.pc = address;
    return 1;
}

static int push_word(CPU *cpu, uint16_t value){
    if(cpu == NULL || cpu -> spr.sp <= STACK_LOW_ADDRESS ||
        cpu -> spr.sp > STACK_EMPTY_ADDRESS ||
        (cpu -> spr.sp % WORD_SIZE_BYTES) != 0){
        return 0;
    }

    uint16_t saved_mar = cpu -> spr.mar;
    uint16_t saved_mdr = cpu -> spr.mdr;
    uint16_t address = (uint16_t)(cpu -> spr.sp - WORD_SIZE_BYTES);

    cpu -> spr.mar = address;
    cpu -> spr.mdr = value;

    if(!write_memory(&cpu -> memory, &cpu -> spr)){
        cpu -> spr.mar = saved_mar;
        cpu -> spr.mdr = saved_mdr;
        return 0;
    }

    cpu -> spr.sp = address;
    return 1;
}

static int pop_word(CPU *cpu, uint16_t *value){
    if(cpu == NULL || value == NULL){
        return 0;
    }

    if(cpu -> spr.sp < STACK_LOW_ADDRESS ||
        cpu -> spr.sp >= STACK_EMPTY_ADDRESS ||
        (cpu -> spr.sp % WORD_SIZE_BYTES) != 0){
        return 0;
    }

    uint16_t saved_mar = cpu -> spr.mar;
    uint16_t saved_mdr = cpu -> spr.mdr;
    cpu -> spr.mar = cpu -> spr.sp;

    if(!read_memory(&cpu -> memory, &cpu -> spr)){
        cpu -> spr.mar = saved_mar;
        cpu -> spr.mdr = saved_mdr;
        return 0;
    }

    uint16_t popped_value = cpu -> spr.mdr;
    cpu -> spr.mdr = 0u;
    if(!write_memory(&cpu -> memory, &cpu -> spr)){
        cpu -> spr.mar = saved_mar;
        cpu -> spr.mdr = saved_mdr;
        return 0;
    }

    cpu -> spr.mdr = popped_value;
    *value = popped_value;
    cpu -> spr.sp = (uint16_t)(cpu -> spr.sp + WORD_SIZE_BYTES);
    return 1;
}

int alu_push(CPU *cpu, unsigned index){
    if(cpu == NULL || !valid_register(index)){
        return 0;
    }

    return push_word(cpu, gpr_read(&cpu -> gpr, index));
}

int alu_pop(CPU *cpu, unsigned index){
    if(cpu == NULL || !valid_register(index)){
        return 0;
    }

    uint16_t value;
    if(!pop_word(cpu, &value)){
        return 0;
    }

    gpr_write(&cpu -> gpr, index, value);
    return 1;
}

int alu_call(CPU *cpu, uint16_t address){
    if(cpu == NULL || !push_word(cpu, cpu -> spr.pc)){
        return 0;
    }

    cpu -> spr.pc = address;
    return 1;
}

int alu_ret(CPU *cpu){
    uint16_t address;
    if(!pop_word(cpu, &address)){
        return 0;
    }

    cpu -> spr.pc = address;
    return 1;
}

void alu_nop(CPU *cpu){
    (void)cpu;
}

void alu_halt(CPU *cpu){
    if(cpu == NULL){
        return;
    }

    cpu -> halted = true;
}
