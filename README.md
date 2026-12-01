# CMPE 220 Program Layout & Execution

A C11 simulation of recursive `factorial(5)` running on the team's 16-bit CPU
with a four-segment program layout.

## Requirements

- `make`
- A C11 compiler (`cc`, Clang, or GCC)

## Build and Run

```sh
make test   # Build and run all automated tests
make run    # Run recursive factorial on the simulated CPU
make run-c  # Run the original recursive C reference program
make clean  # Remove generated build files
```

The commands work on macOS with Apple Clang and on Linux with GCC or Clang.

## Project 2 Program

The program:

1. Defines `factorial()` recursively in C and calls it from `main`.
2. Hand-translates the C program into the team's assembly and binary ISA.
3. Loads instructions into Code and input/result values into Data.
4. Reserves separate Code, Data, Heap, and Stack segments.
5. Displays four-segment memory at initialization, after every `CALL` and
   `RET`, and at program completion.
6. Displays every fetch-decode-execute clock with all SPRs, all 16 GPRs,
   ALU/data-path inputs and result, and the `Z`, `N`, `C`, and `V` flags.

## Current Foundation

- 16-bit instructions
- 16 general-purpose registers
- 256 bytes of byte-addressed RAM
- `PC`, `IR`, `MAR`, `MDR`, and `SP` special-purpose registers
- Zero, negative, carry, and signed-overflow flags
- Arithmetic, memory, branch, stack, call, and return instructions
- Automated memory, SPR, ALU, and CPU tests

## Repository Layout

| Path | Purpose |
| --- | --- |
| `main.c` | Loads machine code and runs the CPU clock |
| `cpu.c`, `cpu.h` | Fetch, decode, and execute implementation |
| `memory.c`, `memory.h` | Simulated RAM |
| `special_registers.c`, `special_registers.h` | CPU special-purpose registers |
| `alu.c`, `alu.h` | Arithmetic and logical operations |
| `gpr.c`, `gpr.h` | General-purpose registers |
| `opcode.h` | ISA opcodes and addressing modes |
| `programs/` | C and assembly example programs |
| `tests/` | Automated component and CPU tests |
| `docs/memory-layout.md` | Four memory segments and recursive stack-frame design |

## Instruction Format

```text
15            12 11             8 7             5 4              0
+----------------+----------------+---------------+----------------+
|   Operand 2    |   Operand 1    |     Mode      |     Opcode     |
+----------------+----------------+---------------+----------------+
```

RAM stores each 16-bit instruction as two bytes in little-endian order.
