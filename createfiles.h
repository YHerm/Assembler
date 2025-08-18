#ifndef ASSEMBLER_CREATEFILES_H
#define ASSEMBLER_CREATEFILES_H

#include "listutil.h"

void create_entry_file(List* symbols, char* filename);
void create_extern_file(List* symbols, List* symbol_reminders, char* filename);
void create_object_file(int IC, int command_arr[], int DC, int memory_arr[], char* filename);

#endif
