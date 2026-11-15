#include "alu.h"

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
