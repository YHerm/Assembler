#ifndef MACROUTIL_H
#define MACROUTIL_H

#include "listutil.h"

typedef struct Macro
{
    char* name;
    char* buffer;
} Macro;

Macro* find_macro(List* list, char* word);
void free_macro(Macro* macro);

#endif
