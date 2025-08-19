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
 * Iterates through the list of macros and compares each macros name
 * to the first word of the given text.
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

/*
 * Allocates and initializes a new Macro structure.
 * Copies the macro name from the given string and initializes an empty content buffer.
 *
 * @param name_begin  Pointer to the start of the macro name in the source string.
 * @param name_length Length of the macro name.
 * @return Pointer to the newly allocated macro or NULL if allocation fails.
 */
Macro* allocate_macro(char* name_begin, int name_length);

/*
 * Appends new content to an existing macro content string, uses realloc to expand memory as needed.
 *
 * @param macro Pointer to the Macro.
 * @param line  String to append to the macro content.
 * @return GOOD on success or MEMORY_OR_FILE_ERROR if memory allocation fails.
 */
int add_content(Macro* macro, char* line);

#endif
