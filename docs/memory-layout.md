# Four-Segment Memory Design

## RAM Layout

```text
High address
0x0100 +------------------------------+  Empty SP
       | STACK                        |
       | 0x00C0-0x00FF, 64 bytes      |
       | grows downward               |
0x00C0 +------------------------------+  Stack boundary
       | HEAP                         |
       | 0x00A0-0x00BF, 32 bytes      |
       | grows upward                 |
0x00A0 +------------------------------+
       | DATA                         |
       | 0x0080-0x009F, 32 bytes      |
       | fixed range; values may change|
0x0080 +------------------------------+
       | CODE / TEXT                  |
       | 0x0000-0x007F, 128 bytes     |
       | loaded from low to high      |
0x0000 +------------------------------+  Initial PC
Low address
```

| Segment | Byte range | Size | Placement or growth | Contents |
| --- | --- | ---: | --- | --- |
| Code | `0x0000-0x007F` | 128 bytes | Loaded low to high; does not grow | Binary CPU instructions |
| Data | `0x0080-0x009F` | 32 bytes | Fixed address range; does not grow | Mutable input, result, global data |
| Heap | `0x00A0-0x00BF` | 32 bytes | Up | Dynamically allocated data |
| Stack | `0x00C0-0x00FF` | 64 bytes | Down | Arguments and return addresses |

All addresses are byte addresses. Each instruction and stack value is one
16-bit word and therefore occupies two consecutive bytes.

`Fixed address range` describes placement, not read-only data. The loader
places code words consecutively from low addresses toward high addresses.
Code normally remains unchanged while the CPU executes it. Data variables are
assigned addresses when the program is loaded, but instructions may update
their values during execution. Neither segment expands into its neighbor.

## Recursive Factorial Calling Convention

| Register | Purpose |
| --- | --- |
| `R0` | Function argument `n`; function return value |
| `R1` | Restored copy of the caller's `n` |
| `SP` | Address of the current top stack word |
| `PC` | Address of the next instruction |

Each non-base recursive level uses two stack words:

```text
Higher address
+------------------------------+
| saved n                      |  PUSH R0
+------------------------------+
| return address               |  CALL factorial
+------------------------------+  <- SP in called function
Lower address
```

The instruction sequence is:

```text
PUSH R0            ; preserve this level's n
SUB  R0, 1
CALL factorial     ; CALL pushes the return address
POP  R1            ; restore this level's n after RET
MUL  R0, R1        ; R0 = factorial(n - 1) * n
RET
```

For `factorial(5)`, the deepest point contains nine words: one return address
from `main`, four saved arguments, and four recursive return addresses. The
maximum usage is 18 of the available 64 stack bytes.

## Deepest `factorial(5)` Stack

| Address | Value |
| --- | --- |
| `0x00FE` | `0x000A`: return to `main` after its `CALL` |
| `0x00FC` | Saved `n = 5` |
| `0x00FA` | `0x001C`: return to `factorial(5)` after recursive `CALL` |
| `0x00F8` | Saved `n = 4` |
| `0x00F6` | `0x001C`: return to `factorial(4)` after recursive `CALL` |
| `0x00F4` | Saved `n = 3` |
| `0x00F2` | `0x001C`: return to `factorial(3)` after recursive `CALL` |
| `0x00F0` | Saved `n = 2` |
| `0x00EE` | `0x001C`: return to `factorial(2)`; current `SP` |
