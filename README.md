# CMPE 220 Program Layout & Execution

A C11 software simulation of a 16-bit CPU. This repository is the independent starting point for Project 2 and reuses the tested CPU, ISA, ALU, registers, flags, RAM, and fetch-decode-execute cycle from the CPU Design project.

## Requirements

- `make`
- A C11 compiler (`cc`, Clang, or GCC)

## Build and Run

```sh
make test   # Build and run all automated tests
make run    # Run the CPU simulator and print the FDE trace
make run-c  # Run the current C factorial reference program
make clean  # Remove generated build files
```

The commands work on macOS with Apple Clang and on Linux with GCC or Clang.

## Project 2 Goal

The final program will:

1. Define a recursive function in C and call it from `main`.
2. Hand-translate the C program into this CPU's assembly and binary instructions.
3. Load the executable instructions into simulated RAM.
4. Divide memory into code, data, heap, and stack segments.
5. Display all four segments at program start, during every recursive call, and at program completion.
6. Simulate and display each fetch-decode-execute CPU clock cycle.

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
