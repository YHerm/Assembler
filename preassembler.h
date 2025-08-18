#ifndef PREASEEMBLER_H
#define PREASEEMBLER_H

#include <stdio.h>
#include "listutil.h"

/*
 * Perform the pre assembly step
 * 	Expands macros
 * 	Checks for line length and syntax errors
 * 	Writes processed lines to a pre assembly file
 *
 * @param file               Pointer to original source file pointer.
 * @param filename           Pointer to base filename.
 * @param result             represents exit state of function.
 * @param macros             Pointer to list of macros.
 * @param saved_words        Array of reserved word.
 * @param saved_words_count  Couner for reserved words.
 * @return File pointer to pre-assembled file on success or NULL on error.
 */
FILE* pre_assemble(FILE* file, char* filename, int* result, List* macros, char** saved_words, int saved_words_count);

#endif
