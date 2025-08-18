#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listutil.h"
#include "strutil.h"
#include "macroutil.h"
#include "constants.h"

/*
 * Find a macro in the list whose name matches the first word of the text.
 * Iterates through the list of macros and compares each macro's name
 * to the first word of the given text.
 *
 * @param macros List of macros.
 * @param text Input text to check (first word is compared).
 * @return Pointer to the matching Macro, or NULL if not found.
 */
Macro* find_macro(List* macros, char* text)
{
    Node* ptr = macros->head; /* Current node in the iteration */
    while (ptr)
    {
        Macro* macro = ptr->data; /* Current macro in the iteration */
        if (is_first_word_equal(macro->name, text)) return macro;
        ptr = ptr->next;
    }
    return NULL;
}

/*
 * Frees memory allocated for the macro's name, content, and the macro structure itself.
 *
 * @param macro Pointer to the macro to free.
 */
void free_macro(Macro* macro)
{
    free(macro->name);
    free(macro->content);
    free(macro);
}

Macro* allocate_macro(char* name_begin, int name_length)
{
    Macro* new_macro = malloc(sizeof(Macro));
    if (!new_macro)
    {
        printf("Memory allocation failed\n");
        return NULL;
    }

    new_macro->name = malloc(name_length + 1);
    if (!new_macro->name)
    {
        printf("Memory allocation failed for name\n");
        free(new_macro);
        return NULL;
    }
    strncpy(new_macro->name, name_begin, name_length);
    new_macro->name[name_length] = '\0';

    new_macro->content = malloc(1);
    if (!new_macro->content)
    {
        printf("Memory allocation failed for name\n");
        free(new_macro->name);
        free(new_macro);
        return NULL;
    }
    new_macro->content[0] = '\0';
    return new_macro;
}


int add_content(Macro* macro, char* line)
{
    char* temp; /* Temporary pointer for memory allocation */
    int old_len = strlen(macro->content);
    int line_len = strlen(line);

    temp = realloc(macro->content, old_len + line_len + 1); /* +1 for '\n' or '\0' */
    if (!temp) return MEMORY_OR_FILE_ERROR;

    macro->content = temp;
    strcat(macro->content, line);

    return GOOD;
}