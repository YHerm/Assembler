
#ifndef ASSEMBLER_CREATEFILES_H
#define ASSEMBLER_CREATEFILES_H

void create_extern_file(List *symbols, List *symbol_reminders, char *origin_name);
void create_entry_file(List *symbols, char *origin_name);
#endif