#include <stdio.h>

#include "cpu.h"
#include "memory_layout.h"

static int tests_run;
static int tests_failed;

#define CHECK(condition)                                                        \
    do {                                                                        \
        tests_run++;                                                            \
        if (!(condition)) {                                                     \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            tests_failed++;                                                     \
        }                                                                       \
    } while (0)

_Static_assert(CODE_START == 0x0000u, "code must start at address zero");
_Static_assert(CODE_LIMIT == DATA_START, "code and data must be contiguous");
_Static_assert(DATA_LIMIT == HEAP_START, "data and heap must be contiguous");
_Static_assert(HEAP_LIMIT == STACK_LOW_ADDRESS,
    "heap and stack must be contiguous");
_Static_assert(STACK_HIGH_LIMIT == MEMORY_SIZE, "stack must end with RAM");
_Static_assert((CODE_SIZE + DATA_SIZE + HEAP_SIZE + STACK_SIZE) == MEMORY_SIZE,
    "segments must cover all RAM");
_Static_assert((STACK_LOW_ADDRESS % WORD_SIZE_BYTES) == 0u,
    "stack must start on a word boundary");

int main(void) {
    CPU cpu;
    init_cpu(&cpu);

    CHECK(MEMORY_SIZE == 256u);
    CHECK(CODE_SIZE == 128u);
    CHECK(DATA_SIZE == 32u);
    CHECK(HEAP_SIZE == 32u);
    CHECK(STACK_SIZE == 64u);
    CHECK(STACK_CAPACITY_WORDS == 32u);
    CHECK(cpu.spr.sp == STACK_EMPTY_ADDRESS);

    if (tests_failed != 0) {
        fprintf(stderr, "%d of %d memory-layout checks failed.\n",
            tests_failed, tests_run);
        return 1;
    }

    printf("Memory layout: %d checks passed.\n", tests_run);
    return 0;
}
