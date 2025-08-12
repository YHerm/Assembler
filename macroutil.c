#include <stdio.h>
#include <stdlib.h>
#include "listutil.h"
#include "strutil.h"
#include "macroutil.h"

Macro* find_macro(List* list, char* word)
{
    Node* ptr = list->head;
    while (ptr != NULL)
    {
        Macro* macro = ptr->data;
        if (is_first_word_equal(macro->name, word))
        {
            return macro;
        }
        ptr = ptr->next;
    }
    return NULL;
}

void free_macro(Macro* macro)
{
    free(macro->name);
    free(macro->buffer);
    free(macro);
}