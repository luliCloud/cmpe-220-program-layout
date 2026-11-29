# cmpe-220

SJSU CMPE 220 CPU design project: a C simulator of a 16-bit CPU.

The datapath is built from separate modules (general-purpose registers, special registers, ALU, and memory) that a `CPU` struct ties together. Each simulated clock performs one fetch-decode-execute cycle and prints the resulting CPU and RAM state.

## Architecture

| Piece | Role |
| --- | --- |
| General-purpose registers | 16 registers, each 16 bits (`R0`–`R15`) |
| Special registers | Program counter (`PC`), instruction register (`IR`), memory address register (`MAR`), memory data register (`MDR`), stack pointer (`SP`) |
| Flags | Negative (`N`), zero (`Z`), carry (`C`), overflow (`V`) |
| ALU | Arithmetic, logic, shifts, compare, memory, stack, and control operations |
| Memory | 256 bytes (128 little-endian 16-bit words). Reads and writes use `MAR`/`MDR` and require an even address |

`init_cpu` clears the registers, flags, and memory. `fetch_instruction` copies `PC` into `MAR`, reads that word into `MDR` and `IR`, then adds 2 to `PC`.

For direct-memory instructions, the 4-bit memory operand is a word index from 0 through 15, not a byte address. Because RAM is byte-addressed and one 16-bit word occupies two bytes, the CPU calculates the starting byte address as `operand * 2`. For example, operand `0xF` selects word 15 at byte address `0x1E`.

## Build and test

Requires a C11 compiler (`cc` by default) and `make`.

```sh
make test   # build the simulator and tests, then run them
make run    # build and run the simulator
make clean  # remove the build directory
```

`make test` runs the memory, special-register, ALU, and CPU tests; runs the simulator; and checks the memory print fixture. `make run` executes a manually encoded assembly program for `(4 + 3) * 8`. After every instruction it prints the decoded instruction, SPR, flags, all GPRs, and a 16-word RAM block in hexadecimal, binary, and ASCII.

## Layout

```
alu.c / alu.h                   arithmetic and logic
cpu.c / cpu.h                   CPU state and fetch-decode-execute
flags.h                         N, Z, C, V
gpr.c / gpr.h                   general-purpose registers
memory.c / memory.h             byte memory and word access
special_registers.c / .h        PC, IR, MAR, MDR, flags
main.c                          clock loop, trace, and example program
tests/                          memory, SPR, ALU, and CPU tests
Makefile
```
