# cmpe-220

SJSU CMPE 220 CPU design project: a C simulator of a 16-bit CPU.

The datapath is built from separate modules (general-purpose registers, special registers, ALU, and memory) that a `CPU` struct ties together. Instruction fetch loads a word from memory into the instruction register and advances the program counter by two bytes. Decode and full instruction execution are still in progress.

## Architecture

| Piece | Role |
| --- | --- |
| General-purpose registers | 16 registers, each 16 bits (`R0`–`R15`) |
| Special registers | Program counter (`PC`), instruction register (`IR`), memory address register (`MAR`), memory data register (`MDR`) |
| Flags | Negative (`N`), zero (`Z`), carry (`C`), overflow (`V`) |
| ALU | Add, subtract, compare, AND, OR, XOR, NOT, multiply, and divide, updating flags |
| Memory | 256 bytes (128 little-endian 16-bit words). Reads and writes use `MAR`/`MDR` and require an even address |

`init_cpu` clears the registers, flags, and memory. `fetch_instruction` copies `PC` into `MAR`, reads that word into `MDR` and `IR`, then adds 2 to `PC`.

## Build and test

Requires a C11 compiler (`cc` by default) and `make`.

```sh
make test   # build the simulator and tests, then run them
make run    # build and run the simulator
make clean  # remove the build directory
```

`make test` runs the memory and special-register tests, runs the simulator, and checks printed memory against `tests/expected/memory_print.txt`.

The simulator binary is linked from `main.c`, which is kept local and is not part of this repository. `make test` and `make run` need that file present.

## Layout

```
alu.c / alu.h                   arithmetic and logic
cpu.c / cpu.h                   CPU state, init, and fetch
flags.h                         N, Z, C, V
gpr.c / gpr.h                   general-purpose registers
memory.c / memory.h             byte memory and word access
special_registers.c / .h        PC, IR, MAR, MDR, flags
tests/                          memory and special-register tests
Makefile
```
