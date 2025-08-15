#ifndef PREASSEMBLER_H
#define PREASSEMBLER_H

#include <stdio.h>
#include "listutil.h"

FILE* pre_assemble(FILE* file, char* filename, int* result, List* macros, char** saved_words, int saved_words_count);

#endif
