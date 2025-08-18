#ifndef PREASEEMBLER_H
#define PREASEEMBLER_H

#include <stdio.h>
#include "listutil.h"

/*
 * Perform the pre assemble step.
 * Expands macros
 * Checks for line length and syntax errors
 * Writes processed lines to a pre assembly file
 *
 * @param file               Original source file pointer.
 * @param filename           The base filename.
 * @param result             Represents exit state of function.
 * @param macros             Pointer to list of macros to fill up.
 * @param saved_words        Array of reserved words.
 * @param saved_words_count  Number of reserved words.
 * @return File pointer to pre-assembled file on success or NULL on error.
 */
FILE* pre_assemble(FILE* file, char* filename, int* result, List* macros, char** saved_words, int saved_words_count);

#endif
