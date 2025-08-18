#ifndef FIRSTWALKTHROUGH_H
#define FIRSTWALKTHROUGH_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listutil.h"

int walkthrough(FILE* file, List* symbols, List* macros, int* IC, int** command_arr, int* DC, int** memory_arr, char** saved_words,
                int saved_words_count, List* symbol_reminders);

#endif
