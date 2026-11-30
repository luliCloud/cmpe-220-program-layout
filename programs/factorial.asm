; Manual translation of programs/factorial.c
; Calling convention:
;   R0 = argument n and return value
;   R1 = caller's restored n
;   R2 = data-segment address
;   R3 = shift count used to construct 0x0080
;
; Data segment:
;   [0x0080] = input n
;   [0x0082] = factorial result

main:
0x00  0x8221  LDI   R2, 8
0x02  0x4321  LDI   R3, 4
0x04  0x320D  SHL   R2, R3       ; R2 = 8 << 4 = 0x0080
0x06  0x2062  LOAD  R0, [R2]     ; R0 = input n
0x08  0x10D8  CALL  0x10         ; Push return address 0x0A
0x0A  0x2224  ADD   R2, 2        ; R2 = result address 0x0082
0x0C  0x02A3  STORE [R2], R0
0x0E  0x001B  HALT

factorial:
0x10  0x1030  CMP   R0, 1
0x12  0x16D5  JGT   0x16
0x14  0x0019  RET                ; Base case returns R0 = 1

recursive_case:
0x16  0x0016  PUSH  R0           ; Save this call's n
0x18  0x1025  SUB   R0, 1
0x1A  0x10D8  CALL  0x10         ; Push return address 0x1C
0x1C  0x0117  POP   R1           ; Restore this call's n
0x1E  0x1006  MUL   R0, R1       ; R0 = factorial(n - 1) * n
0x20  0x0019  RET
