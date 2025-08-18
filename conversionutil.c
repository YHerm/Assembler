#include <stdio.h>
#include <stdlib.h>

char* to_four_base(int value, int bits)
{
    int i;
    char letters[4] = {'a', 'b', 'c', 'd'};
    int digits = (bits + 1) / 2; /* number of base-4 digits we can represent */
    char* output = malloc(digits + 1); /* +1 for null terminator */

    if (!output) return NULL; /* malloc failed */

    for (i = digits - 1; i >= 0; i--)
    {
        int digit = value % 4;        /* extract base-4 digit */
        output[i] = letters[digit];   /* map 0→a, 1→b, 2→c, 3→d */
        value /= 4;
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
