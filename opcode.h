#ifndef OPCODE_H
#define OPCODE_H

typedef enum {
    MOV = 0,
    LDI = 1,
    LOAD = 2,
    STORE = 3,
    ADD = 4,
    SUB = 5,
    MUL = 6,
    DIV = 7,
    MOD = 8,
    OR = 9,
    AND = 10,
    NOT = 11,
    XOR = 12,
    SHL = 13,
    SHR = 14,
    SAR = 15,
    CMP = 16,
    JMP = 17,
    JE = 18,
    JNE = 19,
    JLT = 20,
    JGT = 21,
    PUSH = 22,
    POP = 23,
    CALL = 24,
    RET = 25,
    NOP = 26,
    HALT = 27
} Opcode;

typedef enum {
    MODE_REGISTER_REGISTER = 0,
    MODE_REGISTER_IMMEDIATE = 1,
    MODE_REGISTER_DIRECT_MEMORY = 2,
    MODE_REGISTER_INDIRECT_MEMORY = 3,
    MODE_DIRECT_MEMORY_REGISTER = 4,
    MODE_INDIRECT_MEMORY_REGISTER = 5,
    MODE_ADDRESS = 6,
    MODE_RESERVED = 7
} AddressingMode;

#endif // OPCODE_H
