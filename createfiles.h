
#ifndef ASSEMBLER_CREATEFILES_H
#define ASSEMBLER_CREATEFILES_H

void create_extern_file(List *symbols, List *symbol_reminders, char *originName);
void create_entry_file(List *symbols, char *originName);
#endif //ASSEMBLER_CREATEFILES_H