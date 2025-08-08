#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "constants.h"

typedef struct Symbol
{
    char* name;
    int address;
    char* type;
} Symbol;

int is_symbol(char* ptr)
{
    while (!isspace(*(ptr++)))
    {
        ptr++;
    }
    if (*ptr == ':') return 1;
    return 0;
}

FILE* walkthrough(FILE* file)
{
    int IC = 0, DC = 0;
    char buffer[MAX_LINE_LENGTH] = {0};
    char* ptr;
    List list = {NULL, NULL};
    char* data_words[] = {".data", ".string", ".mat"};
    int data_words_len = sizeof(data_words) / sizeof(data_words[0]);
    int is_symbol_statement = 0;
    int found_error = 0;

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        ptr = skip_spaces(buffer);

        if (is_symbol_statement(ptr))
        {
            if (!isalpha(ptr[0]))
            {
                printf("Found error: Symbol must start with an 'abc' character! %s\n", buffer);
                found_error = 1;
            }
            int count = 1;
            while (ptr[count] != ':' && ! found_error)
            {
                if (count > MAX_SYMBOL_LENGTH)
                {
                    found_error = 1;
                    printf("Found error: Symbol must be %d or less characters! %s\n", MAX_SYMBOL_LENGTH, buffer);
                }
                if (!isdigit(ptr[count]) && !isalpha(ptr[count]))
                {
                    found_error = 1;
                    printf("Found error: All characters in Symbol must be an 'abc' character or a digit! %s\n", buffer);
                }
                count++;
            }
            if (!found_error)
            {
                is_symbol_statement = 1;
            }
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
        }

        if (is_first_word_in(ptr, data_words, data_words_len))
        {
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
        }
    }
}
