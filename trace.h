#ifndef TRACE_H
#define TRACE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "cpu.h"

#define BINARY16_LENGTH 19u

void format_binary16(char *buffer, size_t buffer_size, uint16_t value);
void format_value_row(
    char *buffer,
    size_t buffer_size,
    const char *name,
    uint16_t value
);
void format_binary_table_header(
    char *buffer,
    size_t buffer_size,
    const char *name_column
);

void fprint_binary16(FILE *out, uint16_t value);
void trace_print_gpr(FILE *out, const CPU *cpu);
void trace_print_spr(FILE *out, const CPU *cpu);

#endif
