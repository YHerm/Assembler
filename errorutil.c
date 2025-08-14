#include <stdio.h>

void line_print(char* type, char* msg, int line_number)
{
    printf("%s in line %d: %s.\n", type, line_number, msg);
}

void print_error(char* msg, int line_number)
{
    line_print("Error", msg, line_number);
}

void print_warning(char* msg, int line_number)
{
    line_print("Warning", msg, line_number);
}
