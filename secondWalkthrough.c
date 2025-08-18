#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listutil.h"
#include "errorutil.h"
#include "symbolutil.h"
#include "secondWalkthrough.h"
#include "strutil.h"
#include "constants.h"

#define FILE_START 1
#define FIRST_BIT_OF_ADDRESS 2

int line_process_entry(char *line, List *symbols, int line_number) {

    char *first = strtok(line, " \t");
    char *second = strtok(NULL, " \t");
    char *label;
    Symbol *symb;

    if (!first || ((strcmp(first, ".entry") != 0) && (!second || strcmp(second, ".entry") != 0))) {
        return GOOD;
    }

    if(second && strcmp(second, ".entry") == 0) {
    label = strtok(NULL, " \t\n");
    }
    else {
    label = second;
    }

    if (!label) {
        report_error("Entry without a label\n", line_number);
        return ASSEMBLE_ERROR;
    }

    symb = find_symbol(symbols, label);
    if (!symb) {
        report_error("Entry for undefined symbol\n", line_number);
        return ASSEMBLE_ERROR;
    }

    if (symb->type == EXTERN) {
        report_error("Symbol cannot be both extern and entry\n", line_number);
        return ASSEMBLE_ERROR;
    }

    symb->is_entry = 1;
    return GOOD;
}

int add_symbols_addresses(List *symbols, List *symbol_reminders ,int command_arr[]) {
  Node *pointer;
    for (pointer = symbol_reminders->head; pointer != NULL; pointer = pointer->next) {
       SymbolReminder* current = pointer->data;
       Symbol *temp = find_symbol(symbols, current->name);
       if (temp == NULL) {
           printf("Error Variable '%s' not declared\n", current->name);
           return ASSEMBLE_ERROR;
        }
        if (temp->type == EXTERN) {
            command_arr[current->index] = E;
        }
        else  {
            command_arr[current->index] = R;
        }
        command_arr[current->index] += (temp->address << FIRST_BIT_OF_ADDRESS);
    }
return GOOD;
}

int walkthrough_stage_two(FILE* file, List* symbols, List* symbol_reminders, int command_arr[]) {
    char line[MAX_LINE_LENGTH];
    int line_number = FILE_START;
    int success_indicator = GOOD;

    while (fgets(line, sizeof(line), file)) {
        line_number++;
        if (line_process_entry(line, symbols, line_number) != GOOD) {
            success_indicator = ASSEMBLE_ERROR;
        }
    }

    if (add_symbols_addresses(symbols,symbol_reminders ,command_arr) != GOOD) {
        success_indicator = ASSEMBLE_ERROR;
    }

    if (success_indicator != GOOD) {
        return ASSEMBLE_ERROR;
    }

    return GOOD;
}
