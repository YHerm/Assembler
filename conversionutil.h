#ifndef CONVERSIONUTIL_H
#define CONVERSIONUTIL_H

/*
 * Converts an integer value into a custom base 4 representation
 * using the letters abcd instead of the digits 0123.
 *
 * @param value The integer value to convert.
 * @param bits  Number of bits to consider from the value. Must be even.
 * @return Dynamically allocated string containing the base 4 representation or NULL if memory allocation fails.
 */
char* to_four_base(int value, int bits);

/*
 * Calculates how many digits are required to represent a given value in a given base.
 *
 * @param value The integer value to evaluate.
 * @param base  The numerical base to use.
 * @return Number of digits required.
 */
int get_digits_in_base(int value, int base);

/*
 * Determines how many bits are needed to represent a given integer value in binary.
 *
 * @param value The integer value.
 * @return Number of bits required to represent the value in base 2.
 */
int get_number_of_bits(int value);

#endif
