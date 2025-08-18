#include <stdio.h>
#include <stdlib.h>

char* to_four_base(int value, int bits)
{
    char letters[4] = {'a', 'b', 'c', 'd'};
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

int get_digits_in_base(int value, int base)
{
    int digits = 0;
    do
    {
        value /= base;
        digits++;
    }
    while (value > 0);
    return digits;
}

int get_number_of_bits(int value)
{
    return get_digits_in_base(value, 2);
}
