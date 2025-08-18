#include <stdio.h>
#include <stdlib.h>

char* to_4_base(int value, int bits)
{
    static const char letters[4] = {'a', 'b', 'c', 'd'};
    int masked_value = value & ((1 << bits) - 1); /* keep only lowest 'bits' */
    int i;
    int digits = bits / 2;
    char* output = malloc(digits + 1); /* +1 for null terminator */

    if (!output) return NULL; /* malloc failed */

    for (i = 0; i < digits; i++)
    {
        unsigned int digit = (masked_value >> (bits - 2 - i * 2)) & 0x3;
        output[i] = letters[digit];
    }
    output[digits] = '\0'; /* terminate string */
    return output;
}

int digits_in_base2(unsigned int value)
{
    int digits = 0;
    do
    {
        value /= 2;
        digits++;
    } while (value > 0);
    return digits;
}
