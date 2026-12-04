#include "trace.h"

#include <stdio.h>

void format_binary16(char *buffer, size_t buffer_size, uint16_t value) {
    size_t index = 0u;

    if(buffer == NULL || buffer_size == 0u) {
        return;
    }

    for(int bit = 15; bit >= 0; bit--) {
        if(index + 1u >= buffer_size) {
            break;
        }

        buffer[index++] = (value & (uint16_t)(1u << bit)) != 0u ? '1' : '0';
        if((bit == 12 || bit == 8 || bit == 5) &&
            index + 1u < buffer_size) {
            buffer[index++] = ' ';
        }
    }

    buffer[index] = '\0';
}

void format_value_row(
    char *buffer,
    size_t buffer_size,
    const char *name,
    uint16_t value
) {
    char binary[BINARY16_LENGTH + 1u];

    if(buffer == NULL || buffer_size == 0u) {
        return;
    }

    format_binary16(binary, sizeof(binary), value);
    snprintf(buffer, buffer_size, "%-10s  0x%04X  %s\n", name, value, binary);
}

void format_binary_table_header(
    char *buffer,
    size_t buffer_size,
    const char *name_column
) {
    if(buffer == NULL || buffer_size == 0u) {
        return;
    }

    snprintf(buffer, buffer_size, "%-10s  %-6s  Binary\n", name_column, "Hex");
}

void fprint_binary16(FILE *out, uint16_t value) {
    char buffer[BINARY16_LENGTH + 1u];

    format_binary16(buffer, sizeof(buffer), value);
    fputs(buffer, out);
}

static void print_value_row(FILE *out, const char *name, uint16_t value) {
    char buffer[64];

    format_value_row(buffer, sizeof(buffer), name, value);
    fputs(buffer, out);
}

static void print_binary_table_header(FILE *out, const char *name_column) {
    char buffer[64];

    format_binary_table_header(buffer, sizeof(buffer), name_column);
    fputs(buffer, out);
}

void trace_print_gpr(FILE *out, const CPU *cpu) {
    char name[4];

    fputs("GPR\n", out);
    print_binary_table_header(out, "Register");
    for(unsigned index = 0u; index < GPR_COUNT; index++) {
        snprintf(name, sizeof(name), "R%u", index);
        print_value_row(out, name, gpr_read(&cpu->gpr, index));
    }
}

void trace_print_spr(FILE *out, const CPU *cpu) {
    fputs("SPR\n", out);
    print_binary_table_header(out, "Register");
    print_value_row(out, "PC", cpu->spr.pc);
    print_value_row(out, "IR", cpu->spr.ir);
    print_value_row(out, "MAR", cpu->spr.mar);
    print_value_row(out, "MDR", cpu->spr.mdr);
    print_value_row(out, "SP", cpu->spr.sp);
}
