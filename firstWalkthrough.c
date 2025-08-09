#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "constants.h"

#define DATA 0
#define CODE 1
#define EXTERN 2

typedef struct Symbol
{
    char* name;
    int address;
    int type;
} Symbol;

Symbol* get_symbol_if_in_list(List* list, char* word)
{
    Node* ptr = list->head;
    while (ptr != NULL)
    {
        Symbol* symbol = ptr->data;
        if (is_first_word_equal(symbol->name, word))
        {
            return symbol;
        }
        ptr = ptr->next;
    }
    return NULL;
}

int is_symbol(char* ptr)
{
    while (!isspace(*(ptr + 1)))
    {
        ptr++;
    }
    if (*ptr == ':') return 1;
    return 0;
}

int is_valid_symbol(char* symbol, int line_number)
{
    int symbol_len = 1;

    if (!isalpha(symbol[0]))
    {
        printf("Found error in line %d: Symbol must start with an 'abc' character!\n", line_number);
        return 0;
    }
    while (symbol[symbol_len] != ':')
    {
        if (symbol_len == MAX_SYMBOL_LENGTH)
        {
            printf("Found error in line %d: Symbol must be %d or less characters!\n", line_number, MAX_SYMBOL_LENGTH);
            return 0;
        }
        if (!isdigit(symbol[symbol_len]) && !isalpha(symbol[symbol_len]))
        {
            printf("Found error in line %d: All characters in Symbol must be an 'abc' character or a digit!\n", line_number);
            return 0;
        }
        symbol_len++;
    }
    return 1;
}

void free_symbol(Symbol* symbol)
{
    free(symbol->name);
    free(symbol);
}

void print(Symbol* symbol)
{
    printf("%s, %d, %d\n", symbol->name, symbol->address, symbol->type);
}

FILE* walkthrough(FILE* file, int* result)
{
    char* data_words[] = {".data", ".string", ".mat"};
    int data_words_len = sizeof(data_words) / sizeof(data_words[0]);
    char* saved_words[] = {
        "mov", "cmp", "add", "sub", "not", "clr", "lea", "inc", "dec", "jmp", "bne", "red", "prn", "jsr",
        "rts", "stop", "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "PSW", ".data", ".string", ".mat", ".entry", ".extern",
        "data", "string", "mat", "entry", "extern"
    };
    int saved_words_len = sizeof(saved_words) / sizeof(saved_words[0]);
    int IC = 0, DC = 0;
    int line_number = 0;
    int symbol_len = 0;
    char buffer[MAX_LINE_LENGTH] = {0};
    char* ptr;
    List list = {NULL, NULL};
    Symbol* current_symbol = NULL;
    int found_error = 0;

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        line_number++;
        ptr = skip_spaces(buffer);

        if (is_symbol(ptr))
        {
            char* temp = skip_word(ptr);
            temp = skip_spaces(temp);
            if (is_first_word_equal(temp, ".entry") || is_first_word_equal(temp, ".extern"))
            {
                printf("Found warning in line %d: Symbol name before entry/extern!\n", line_number);
            }
            else if (is_valid_symbol(ptr, line_number))
            {
                Symbol* new_symbol = malloc(sizeof(Symbol));
                if (!new_symbol)
                {
                    printf("Memory allocation failed\n");
                    /* clean */
                    *result = MEMORY_OR_FILE_ERROR;
                    return NULL;
                }

                symbol_len = skip_word(ptr) - ptr;
                new_symbol->name = malloc(symbol_len); /* Because of ':' at end of word it already contains one char for \0 */
                if (!new_symbol->name)
                {
                    printf("Memory allocation failed\n");
                    free(new_symbol);
                    /* clean */
                    *result = MEMORY_OR_FILE_ERROR;
                    return NULL;
                }
                strncpy(new_symbol->name, ptr, symbol_len - 1);
                new_symbol->name[symbol_len - 1] = '\0';

                if (is_first_word_in(new_symbol->name, saved_words, saved_words_len))
                {
                    found_error = 1;
                    printf("Found error in line %d: Symbol cannot be named as saved word!\n", line_number);
                    free_symbol(new_symbol);
                }
                else if (get_symbol_if_in_list(&list, ptr) != NULL)
                {
                    found_error = 1;
                    printf("Found error in line %d: Symbol named '%s' defined twice!\n", line_number, new_symbol->name);
                    free_symbol(new_symbol);
                }
                else
                {
                    current_symbol = new_symbol;
                    insert_node(&list, current_symbol);
                }
            }
            else found_error = 1;
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
        }

        if (is_first_word_in(ptr, data_words, data_words_len))
        {
            if (current_symbol != NULL)
            {
                current_symbol->address = DC;
                current_symbol->type = DATA;
            }

            if (is_first_word_equal(ptr, ".data"))
            {
                // find number
                // code number to array
                // find comma or end
            }
        } /* code each type of data */
        /* entry\extern */
        /* code line finding and code */
    }
    do_on_each_data(&list, (void (*)(void*))print); /* delete */
    printf("%d%d\n", IC, found_error); /* delete */
    *result = ASSEMBLE_ERROR; /* make it good */
    /* clean */
    return NULL;
}
