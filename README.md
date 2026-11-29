# CMPE 220 CPU Simulator

A C11 simulation of a 16-bit CPU with 16 registers, an ALU, special-purpose registers, flags, and 256 bytes of RAM.

## Run

Requires `make` and a C11 compiler (`cc`, Clang, or GCC).

```sh
make test   # Build everything and run all automated tests
make run    # Run both CPU programs with a full FDE trace
make run-c  # Run only the original factorial C program
make clean  # Remove generated build files
```

The main command for demonstrating the CPU is:

```sh
make run
```

It runs:

1. Direct assembly program: `(4 + 3) * 8 = 56`
2. C-to-assembly program: `5! = 120`

After every instruction, the simulator prints the decoded instruction, ALU inputs/result, SPR, flags, all GPRs, and RAM in hexadecimal, binary, and ASCII.

## Program Files

| File | Purpose |
| --- | --- |
| `main.c` | Loads machine code into RAM and runs the CPU clock/FDE trace |
| `programs/arithmetic.asm` | Direct assembly example |
| `programs/factorial.c` | Original factorial program written in C |
| `programs/factorial.asm` | Hand translation from C into our ISA |
| `tests/` | Memory, SPR, ALU, and full CPU tests |

## Architecture

- Instruction size: 16 bits
- Instruction layout: `operand2[15:12] operand1[11:8] mode[7:5] opcode[4:0]`
- RAM: 256 byte-addressed bytes, storing 128 little-endian 16-bit words
- Registers: 16 general-purpose registers plus `PC`, `IR`, `MAR`, `MDR`, and `SP`
- Flags: zero (`Z`), negative (`N`), carry (`C`), and signed overflow (`V`)
