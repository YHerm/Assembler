#ifndef FIRSTWALKTHROUGH_H
#define FIRSTWALKTHROUGH_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listutil.h"

/*
 * Perform the first walkthrough of the source file.
 * Parses each line, validates syntax, processes directives (.data, .string, .mat,
 * .extern, .entry), and encodes instructions into memory.
 * Builds the symbol and macro tables, updates IC (instruction counter)
 * and DC (data counter), and records symbol references for later resolution.
 *
 * @param file Input file containing assembly source.
 * @param symbols List of symbols (symbol table) to populate.
 * @param macros List of macros to validate against.
 * @param IC Pointer to instruction counter (updated as instructions are added).
 * @param command_arr Pointer to array of encoded commands (allocated/expanded).
 * @param DC Pointer to data counter (updated as data is added).
 * @param memory_arr Pointer to array holding data segment (allocated/expanded).
 * @param saved_words Array of reserved words (keywords, directives, registers).
 * @param saved_words_count Number of reserved words in saved_words.
 * @param symbol_reminders List of symbol references to resolve later.
 *
 * @return GOOD on success, ASSEMBLE_ERROR if errors were found,
 *         MEMORY_OR_FILE_ERROR on allocation or file read failure.
 */
int walkthrough(FILE* file, List* symbols, List* macros, int* IC, int** command_arr, int* DC, int** memory_arr, char** saved_words,
                int saved_words_count, List* symbol_reminders);

#endif
