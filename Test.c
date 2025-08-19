#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

int is_first_word_start_with(char* str1, char* str2) {
    while (*str1 && !isspace(*str1) && *str2 && !isspace(*str2))
    {
        if (*str1 != *str2) return 0;
        str1++;
        str2++;
    }
    return (*str2 == '\0' || isspace(*str2));
}

int main() {
    printf("%d\n",is_first_word_start_with(".mat[2][3]", ".mat"));
    return 0;
}