#ifndef SECONDWALKTHROUGH_H
#define SECONDWALKTHROUGH_H

#include <stdio.h>
#include "listutil.h"

/*
 * Perform the second stage of the assembler
 * Processes entry commands line by line.
 * Updates command array with correct symbol addresses.
 *
 * @param file              Input file pointer to the source code.
 * @param symbols           Pointer to the symbol table.
 * @param symbol_reminders  Pointer to the list of symbol reminders.
 * @param command_arr       Array of machine code.
 * @return GOOD if stage two succeeds or ASSEMBLE_ERROR if errors occur.
 */
int walkthrough_stage_two(FILE* file, List* symbols, List* symbol_reminders, int command_arr[]);

#endif //SECONDWALKTHROUGH_H
