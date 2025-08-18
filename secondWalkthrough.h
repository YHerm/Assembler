#ifndef ASSEMBLER_SECONDWALKTHROUGH_H
#define ASSEMBLER_SECONDWALKTHROUGH_H

#include <stdio.h>
#include "listutil.h"

int line_process_entry(char* line, List* symbols, int line_number);
int add_symbols_addresses(List* symbols, List* symbol_reminders, int command_arr[]);
int walkthrough_stage_two(FILE* file, List* symbols, List* symbol_reminders, int command_arr[]);

#endif