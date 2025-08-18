#ifndef ASSEMBLER_SECONDWALKTHROUGH_H
#define ASSEMBLER_SECONDWALKTHROUGH_H

#include <stdio.h>
#include "listutil.h"

/*
 * Process a line to check for and handle the ".entry" directive.
 * If the directive is found, validates the associated label and marks
 * the corresponding symbol as an entry.
 *
 * @param line         The current line of assembly code.
 * @param symbols      Pointer to the list of defined symbols.
 * @param line_number  The current line number in the source file.
 * @return GOOD if processed successfully or ASSEMBLE_ERROR on error.
 */
int line_process_entry(char* line, List* symbols, int line_number);

/*
 * Resolve symbol addresses and update the command array with the correct
 * addressing values for each symbol reminder.
 *
 * @param symbols            Pointer to the symbol table.
 * @param symbol_reminders   Pointer to the list of symbol reminders.
 * @param command_arr        Array of machine code commands.
 * @return GOOD if all addresses resolved successfully or ASSEMBLE_ERROR if a symbol is missing.
 */
int add_symbols_addresses(List* symbols, List* symbol_reminders, int command_arr[]);

/*
 * Perform the second stage of the assembler
 *  Processes entry commands line by line.
 *  Updates command array with correct symbol addresses.
 *
 * @param file              Input file pointer to the source code.
 * @param symbols           Pointer to the symbol table.
 * @param symbol_reminders  Pointer to the list of symbol reminders.
 * @param command_arr       Array of machine code.
 * @return GOOD if stage two succeeds or ASSEMBLE_ERROR if errors occur.
 */
int walkthrough_stage_two(FILE* file, List* symbols, List* symbol_reminders, int command_arr[]);

#endif