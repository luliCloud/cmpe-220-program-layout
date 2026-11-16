#ifndef FLAGS_H
#define FLAGS_H

#include <stdbool.h>

typedef struct {
    bool n; // n for negative
    bool z; // z for zero
    bool c; // c for carry
    bool v; // v for overflow
} Flags;

#endif // FLAGS_H
