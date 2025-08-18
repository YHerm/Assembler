#ifndef MACROUTIL_H
#define MACROUTIL_H

#include "listutil.h"

/* Represents a macro in assembly. */
typedef struct Macro
{
    char* name; /* Macro name */
    char* content; /* Macro content */
} Macro;

/*
 * Find a macro in the list whose name matches the first word of the text.
 *
 * @param macros List of macros.
 * @param text Input text, where the first word is checked against macro names.
 * @return Pointer to the matching Macro, or NULL if not found.
 */
Macro* find_macro(List* macros, char* text);

/*
 * Free a macro structure. Frees the memory allocated for the macro's name, content, and the macro itself.
 *
 * @param macro Pointer to the macro to free.
 */
void free_macro(Macro* macro);

Macro* allocate_macro(char* name_begin, int name_length);
int add_content(Macro* macro, char* line);

#endif
