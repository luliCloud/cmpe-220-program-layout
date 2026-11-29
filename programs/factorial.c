#include <stdint.h>
#include <stdio.h>

int main(void) {
    uint16_t result = 1;

    for(uint16_t number = 5; number > 1; number--) {
        result = (uint16_t)(result * number);
    }

    printf("5! = %u\n", result);
    return result == 120 ? 0 : 1;
}
