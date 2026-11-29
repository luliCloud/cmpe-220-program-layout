; Hand translation of programs/factorial.c
; R0 = result, R1 = number, RAM word 15 = final result

0x00  LDI   R0, 1
0x02  LDI   R1, 5
0x04  CMP   R1, 1
0x06  JE    0x0E
0x08  MUL   R0, R1
0x0A  SUB   R1, 1
0x0C  JMP   0x04  ; Return to the loop condition (CMP)
0x0E  STORE [0x1E], R0
0x10  HALT
