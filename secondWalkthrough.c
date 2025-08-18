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

#define FILE_START 0







int Line_process_entry(char *line, List *symbols, int lineNumber) {

    char *token = strtok(line, " \t");
    if (!token || strcmp(token, ".entry") != 0) return GOOD;

    char *label = strtok(NULL, " \t\n");
    if (!label) {
        report_error("Entry without a label\n", lineNumber);
        return ASSEMBLE_ERROR;
    }

    label = trim_whitespace(label);


    Symbol *symb = find_symbol(symbols, label);
    if (!symb) {
        report_error("Entry for undefined symbol\n", lineNumber);
        return ASSEMBLE_ERROR;
    }

    if (symb->type == EXTERN) {
        report_error("Symbol cannot be both extern and entry\n", lineNumber);
        return ASSEMBLE_ERROR;
    }

    symb->is_entry = 1;
    return GOOD;
}







int add_symbols_addresses(List *symbols, List *symbol_reminders ,int result[]) {
    for (Node *pointer = symbol_reminders->head; pointer != NULL; pointer = pointer->next) {
       Symbol *temp = find_symbol(symbols, pointer->name);
       if (temp == NULL) {
           printf("Error Variable '%s' not declared\n", pointer->name);
           return ASSEMBLE_ERROR;
        }
        if (temp->type == EXTERN) {
            result[pointer->index] = E;
        }
        else  {
            result[pointer->index] = R;
        }
        result[pointer->index]+= (temp->address << FIRST_BIT);
    }
return GOOD;
}









int walkthrough_stage_two(FILE* file, List* symbols, List* symbol_reminders, int result[]) {
    char line[MAX_LINE_LENGTH];
    int lineNumber = FILE_START;
    int success_indicator = GOOD;

    while (fgets(line, sizeof(line), file)) {
        lineNumber++;
        success_indicator += Line_process_entry(line, symbols, lineNumber);
    }

    success_indicator += add_symbols_addresses(symbols,symbol_reminders ,result);

    if (success_indicator != GOOD) {
        return ASSEMBLE_ERROR;
    }
    return GOOD;
}
