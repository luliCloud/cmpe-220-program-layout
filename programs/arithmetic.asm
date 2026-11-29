; Direct assembly example: (4 + 3) * 8
; R0 = result, RAM word 15 = final result

0x00  LDI   R0, 4
0x02  LDI   R1, 3
0x04  ADD   R0, R1
0x06  LDI   R2, 8
0x08  MUL   R0, R2
0x0A  STORE [0x1E], R0
0x0C  HALT
