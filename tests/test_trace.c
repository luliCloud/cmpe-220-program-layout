#include <stdio.h>
#include <string.h>

#include "trace.h"

static int tests_run;
static int tests_failed;

#define CHECK(condition)                                                        \
    do {                                                                        \
        tests_run++;                                                            \
        if(!(condition)) {                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            tests_failed++;                                                     \
        }                                                                       \
    } while(0)

static void test_binary_instruction_fields(void) {
    char binary[BINARY16_LENGTH + 1u];

    format_binary16(binary, sizeof(binary), 0x5121u);
    CHECK(strcmp(binary, "0101 0001 001 00001") == 0);
    CHECK(strlen(binary) == BINARY16_LENGTH);

    format_binary16(binary, sizeof(binary), 0xFFFFu);
    CHECK(strcmp(binary, "1111 1111 111 11111") == 0);
}

static void test_value_table_format(void) {
    char header[64];
    char row[64];

    format_binary_table_header(header, sizeof(header), "Register");
    CHECK(strcmp(header, "Register    Hex     Binary\n") == 0);

    format_value_row(row, sizeof(row), "R0", 5u);
    CHECK(strcmp(row,
        "R0          0x0005  0000 0000 000 00101\n") == 0);
}

int main(void) {
    test_binary_instruction_fields();
    test_value_table_format();

    printf("Trace tests: %d run, %d failed\n", tests_run, tests_failed);
    return tests_failed == 0 ? 0 : 1;
}
