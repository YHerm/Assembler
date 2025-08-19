#ifndef FILECREATOR_H
#define FILECREATOR_H

#include "listutil.h"

/*
 * Create an entry file containing all symbols marked as entries.
 * Writes each entry name and address into the file.
 * If no entry symbols exist, no file is created.
 *
 * @param symbols   Pointer to the list of symbols.
 * @param filename  Base filename to use when creating the entry file.
 */
void create_entry_file(List* symbols, char* filename);

/*
 * Create an extern file containing all references to external symbols.
 * For each extern symbol, writes its name and all occurrence indexes.
 * If no extern symbols exist, no file is created.
 *
 * @param symbols           Pointer to the list of symbols.
 * @param symbol_reminders  Pointer to the list of symbol references.
 * @param filename          Base filename to use when creating the extern file.
 */
void create_extern_file(List* symbols, List* symbol_reminders, char* filename);

/*
 * Creates an object file that contains
 *   Instruction count and Data count.
 *   Encoded to abcd format instruction words.
 *   Encoded to abcd format data words.
 *
 * @param IC          Instruction counter size.
 * @param command_arr Array of instruction words.
 * @param DC          Data counter size.
 * @param memory_arr  Array of data words.
 * @param filename    Base filename.
 */
void create_object_file(int IC, int command_arr[], int DC, int memory_arr[], char* filename);

#endif
