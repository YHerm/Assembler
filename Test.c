//
// Created by Yoav on 7/25/2025.
//

#include <ctype.h>
#include <stdio.h>
#include <string.h>

char* skip_spaces(char* str)
{
    while (*str && isspace(*str) && *str != '\n') str++;
    return str;
}

int is_first_word_equal(char* str1, char* str2)
{
    while (*str1 && !isspace(*str1) && *str2 && !isspace(*str2))
    {
        if (*str1 != *str2) return 0;
        str1++;
        str2++;
    }
    return (*str1 == '\0' || isspace(*str1)) && (*str2 == '\0' || isspace(*str2)) ? 1 : 0;
}

int main() {
    char str[81] = "0123456789012345678901234578\n";
    printf("'%d'\n", str[79] == '\0');
    printf("'%d'\n", str[80] == '\0');
    printf("'%s'\n", str);
    return 0;
}