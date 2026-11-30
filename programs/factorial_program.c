#include "factorial_program.h"

const ProgramInstruction FACTORIAL_PROGRAM[] = {
    {0x8221u, "LDI   R2, 8"},
    {0x4321u, "LDI   R3, 4"},
    {0x320Du, "SHL   R2, R3"},
    {0x2062u, "LOAD  R0, [R2]"},
    {0x10D8u, "CALL  0x10"},
    {0x2224u, "ADD   R2, 2"},
    {0x02A3u, "STORE [R2], R0"},
    {0x001Bu, "HALT"},
    {0x1030u, "CMP   R0, 1"},
    {0x16D5u, "JGT   0x16"},
    {0x0019u, "RET"},
    {0x0016u, "PUSH  R0"},
    {0x1025u, "SUB   R0, 1"},
    {0x10D8u, "CALL  0x10"},
    {0x0117u, "POP   R1"},
    {0x1006u, "MUL   R0, R1"},
    {0x0019u, "RET"}
};

const size_t FACTORIAL_PROGRAM_COUNT =
    sizeof(FACTORIAL_PROGRAM) / sizeof(FACTORIAL_PROGRAM[0]);
