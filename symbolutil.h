#ifndef SYMBOLUTIL_H
#define SYMBOLUTIL_H

#define MAX_SYMBOL_LENGTH 30

#include "symbolutil.h"
#include "listutil.h"

typedef struct Symbol
{
    char* name;
    int address;
    int type;
    int is_entry;
} Symbol;

typedef struct SymbolReminder
{
    char* name;
    int index;
} SymbolReminder;

Symbol* find_symbol(List* symbols, char* word);
int is_symbol_definition(const char* word);
int is_valid_symbol(char* symbol_name, char* saved_words[], int saved_words_len, List* symbols, int line, List* macros);
void free_symbol(Symbol* symbol);
void free_symbol_reminder(SymbolReminder* symbol_reminder);


#endif
