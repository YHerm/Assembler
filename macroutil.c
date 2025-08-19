#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listutil.h"
#include "strutil.h"
#include "macroutil.h"
#include "constants.h"

/*
 * Find a macro in the list whose name matches the first word of the text.
 * Iterates through the list of macros and compares each macros name
 * to the first word of the given text.
 *
 * @param macros List of macros.
 * @param text Input text to check.
 * @return Pointer to the matching macro or NULL if not found.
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

/*
 * Allocates and initializes a new Macro structure.
 * Copies the macro name from the given string and initializes an empty content buffer.
 *
 * @param name_begin  Pointer to the start of the macro name in the source string.
 * @param name_length Length of the macro name.
 * @return Pointer to the newly allocated macro or NULL if allocation fails.
 */
Macro* allocate_macro(char* name_begin, int name_length)
{
    Macro* new_macro = malloc(sizeof(Macro)); /* Allocate memory for Macro struct */
    if (!new_macro)
    {
        printf("Memory allocation failed\n");
        return NULL;
    }

    new_macro->name = malloc(name_length + 1); /* +1 for null terminator */
    if (!new_macro->name)
    {
        printf("Memory allocation failed for name\n");
        free(new_macro); /* Free in case of errors */
        return NULL;
    }
    strncpy(new_macro->name, name_begin, name_length);
    new_macro->name[name_length] = '\0';  /* Ensure null termination */


    new_macro->content = malloc(1);  /* Start with an empty string */
    if (!new_macro->content)
    {
        printf("Memory allocation failed for name\n");
        free(new_macro->name); /* Free in case of errors */
        free(new_macro); /* Free in case of errors */
        return NULL;
    }
    new_macro->content[0] = '\0'; /* Initialize as empty string */
    return new_macro;
}

/*
 * Appends new content to an existing macro content string, uses realloc to expand memory as needed.
 *
 * @param macro Pointer to the Macro.
 * @param line  String to append to the macro content.
 * @return GOOD on success or MEMORY_OR_FILE_ERROR if memory allocation fails.
 */
int add_content(Macro* macro, char* line)
{
    char* temp; /* Temporary pointer for memory allocation */
    int old_len = strlen(macro->content); /* Current length of macro content */
    int line_len = strlen(line); /* Length of new line to append */

    /* Reallocate content buffer to fit old + new content */
    temp = realloc(macro->content, old_len + line_len + 1); /* +1 for '\n' or '\0' */
    if (!temp) return MEMORY_OR_FILE_ERROR;

    macro->content = temp;  /* Update pointer after realloc */
    strcat(macro->content, line); /* Append new line to content */

    return GOOD; /* Operation completed succesfully */
}