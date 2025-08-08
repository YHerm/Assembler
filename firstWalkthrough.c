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

Symbol* get_if_in_list(List* list, char* word)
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
    Symbol* current_symbol = NULL;;
    char* data_words[] = {".data", ".string", ".mat"};
    int data_words_len = sizeof(data_words) / sizeof(data_words[0]);
    int found_error = 0;

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        ptr = skip_spaces(buffer);

        if (is_symbol(ptr))
        {
            if (!isalpha(ptr[0]))
            {
                printf("Found error: Symbol must start with an 'abc' character! %s\n", buffer);
                found_error = 1;
            }
            int name_len = 1;
            while (ptr[name_len] != ':' && ! found_error)
            {
                if (name_len > MAX_SYMBOL_LENGTH)
                {
                    found_error = 1;
                    printf("Found error: Symbol must be %d or less characters! %s\n", MAX_SYMBOL_LENGTH, buffer);
                }
                if (!isdigit(ptr[name_len]) && !isalpha(ptr[name_len]))
                {
                    found_error = 1;
                    printf("Found error: All characters in Symbol must be an 'abc' character or a digit! %s\n", buffer);
                }
                name_len++;
            }
            if (!found_error)
            {
                Symbol *new_symbol = malloc(sizeof(Symbol));
                if (!new_symbol) {
                    printf("Memory allocation failed\n");
                    /* clean */
                    return NULL;
                }

                new_symbol->name = malloc(name_len); /* 'name_len' already bigger by one then name because of ++ on end of loop. */
                if (!new_symbol->name) {
                    printf("Memory allocation failed for name\n");
                    free(new_symbol);
                    /* clean */
                    return NULL;
                }
                strncpy(new_symbol->name, ptr, name_len - 1);
                new_symbol->name[name_len] = '\0';

                if (get_if_in_list(&list, ptr) != NULL)
                {
                    found_error = 1;
                    printf("Found error: Symbol named '%s' defined twice! \n", new_symbol->name);
                } else
                {
                    current_symbol = new_symbol;
                    insert_node(&list, current_symbol);
                }
            }
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
        }

        if (is_first_word_in(ptr, data_words, data_words_len))
        {
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
            if (current_symbol != NULL)
            {
                current_symbol->address = DC;
                current_symbol->type = DATA;
            }
        }
    }
}
