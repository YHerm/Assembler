#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#include <stdio.h>
#include <stdlib.h>

#define BASE_FOUR_VALUE 4 /* The numerical value of the base which is needed for apropriate calculations */

/*
 * Converts an integer value into a custom base 4 representation
 * using the letters abcd instead of the digits 0123.
 *
 * @param value The integer value to convert.
 * @param bits  Number of bits to consider from the value.
 * @return Dynamically allocated string containing the base 4 representation or NULL if memory allocation fails.
 */
char* to_four_base(int value, int bits)
{
    int i;
    char letters[BASE_FOUR_VALUE] = {'a', 'b', 'c', 'd'};
    int digits = (bits + 1) / 2; /* Number of base-4 digits */
    char* output = malloc(digits + 1); /* +1 for null terminator */
    if (!output) return NULL;

    /* Mask value into its two's complement representation of "bits" */
    unsigned int mask = (1u << bits) - 1;   // e.g. bits=8 => mask=0xFF
    unsigned int twos_complement_value = (unsigned int)value & mask;

    /* Convert to base-4 */
    for (i = digits - 1; i >= 0; i--)
    {
        int digit = twos_complement_value % BASE_FOUR_VALUE;
        output[i] = letters[digit];
        twos_complement_value /= BASE_FOUR_VALUE;
    }

    output[digits] = '\0';
    return output;
}

/*
 * Calculates how many digits are needed to represent
 * a value in a given base.
 *
 * @param value The integer value.
 * @param base  The base checked convert into.
 * @return The number of digits required.
 */
int get_digits_in_base(int value, int base)
{
    int digits = 0;
    do
    {
        value /= base;
        digits++; /* count digits */
    }
    while (value > 0);
    return digits;
}

/*
 * Calculates the number of bits required
 * to represent a given integer value in binary.
 *
 * @param value The integer value.
 * @return The number of bits needed.
 */
int get_number_of_bits(int value)
{
    return get_digits_in_base(value, 2);
}


int main() {
    int value = -5 << 2;
    printf("%d\n", value);
    printf("%s\n", to_four_base(-20, 10));
    return 0;
}