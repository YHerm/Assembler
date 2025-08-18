#include <stdio.h>
#include <stdlib.h>

/*
 * Converts an integer value into a custom base 4 representation
 * using the letters abcd instead of the digits 0123.
 *
 * @param value The integer value to convert.
 * @param bits  Number of bits to consider from the value. Must be even.
 * @return Dynamically allocated string containing the base 4 representation or NULL if memory allocation fails.
 */
char* to_four_base(int value, int bits)
{
    char letters[4] = {'a', 'b', 'c', 'd'}; /* Base-4 digit mapping */
    int masked_value = value & ((1 << bits) - 1); /* Keep only lowest 'bits' */
    int i;
    int digits = bits / 2; /* Number of base-4 digits */
    char* output = malloc(digits + 1); /* +1 for null terminator */

    if (!output) return NULL; /* Malloc failed */

    for (i = 0; i < digits; i++)
    {
        /* Extract two bits at a timefrom the most significant to the least */
        unsigned int digit = (masked_value >> (bits - 2 - i * 2)) & 0x3;
        output[i] = letters[digit];
    }
    output[digits] = '\0'; /* Terminate string */
    return output;
}

/**
 * Calculates how many digits are required to represent a given value in a given base.
 *
 * @param value The integer value to evaluate.
 * @param base  The numerical base to use.
 * @return Number of digits required.
 */
int get_digits_in_base(int value, int base)
{
    int digits = 0; /* Counter for digit count */
    do
    {
        value /= base; /* Divide by base each iteration */
        digits++;
    }
    while (value > 0);
    return digits;
}

/**
 * Determines how many bits are needed to represent a given integer value in binary.
 *
 * @param value The integer value.
 * @return Number of bits required to represent the value in base 2.
 */
int get_number_of_bits(int value)
{
    return get_digits_in_base(value, 2);
}
