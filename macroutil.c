#include <stdio.h>
#include <stdlib.h>
#include "listutil.h"
#include "strutil.h"
#include "macroutil.h"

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