#include <stdint.h>
#include <stdio.h>

static uint16_t factorial(uint16_t number) {
    if(number <= 1u) {
        return 1u;
    }

    return (uint16_t)(number * factorial((uint16_t)(number - 1u)));
}

int main(void) {
    const uint16_t input = 5u;
    const uint16_t result = factorial(input);

    printf("factorial(%u) = %u\n", input, result);
    return result == 120u ? 0 : 1;
}
