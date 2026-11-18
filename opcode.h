#ifndef OPCODE_H
#define OPCODE_H

typedef enum {
    MOV = 0,
    ADD = 1,
    SUB = 2,
    MUL = 3,
    DIV = 4,
    OR = 5,
    AND = 6,
    NOT = 7,
    XOR = 8,
    JMP = 9,
    JE = 10,
    JNE = 11,
    JLT = 12,
    JGT= 13,
    CMP = 14,
    HALT = 15,
    LOAD = 16,
    STORE = 17
} Opcode;

#endif