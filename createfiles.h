
#ifndef ASSEMBLER_CREATEFILES_H
#define ASSEMBLER_CREATEFILES_H

static void create_extern_file(List *symbolTable, List *indexlist, char *originName);
static void create_entry_file(List *symbolTable, char *originName);
#endif //ASSEMBLER_CREATEFILES_H