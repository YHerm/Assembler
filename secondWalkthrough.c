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

#define FIRST_BIT 2
#define MAX_LINE_LENGTH 1024
#define FILE_START 0


    int Walkthrough_stage_two(FILE* file, List* symbolTable, List indexlist, int result[]) {
        char line[MAX_LINE_LENGTH];
        int lineNumber = FILE_START;
        int success_indicator = GOOD;

        while (fgets(line, sizeof(line), file)) {
            lineNumber++;
            success_indicator += Line_procces_entry(line, symbolTable, lineNumber);
        }

        success_indicator += add_symbols_adresses(symbolTable,indexlist ,result[])

        if (success_indicator != GOOD) {
        return ASSEMBLE_ERROR;
        }
        return GOOD;
    }


int Line_procces_entry(char *line, list *symbolTable, int lineNumber) {
    // line format: ".entry  LABEL"
    char *token = strtok(line, " \t");
    if (!token || strcmp(token, ".entry") != 0) return; // not an entry line

    char *label = strtok(NULL, " \t\n"); // get the symbol name
    if (!label) {
        print_error("Entry without a label\n", lineNumber);
        return ASSEMBLE_ERROR;
    }

    label = trim_whitespace(label);

    // look up symbol in table
    Symbol *symb = find_symbol(symbolTable, label);
    if (!symb) {
        print_error("Entry for undefined symbol '%s'\n", lineNumber, label);
        return ASSEMBLE_ERROR;
    }

    if (symb->type == EXTERN) {
        print_error("Symbol cannot be both extern and entry\n",
               lineNumber);
        return ASSEMBLE_ERROR;
    }

    symb->is_entry = 1;
    return GOOD;
}

int add_symbols_adresses(List *symbolTable, List *indexlist ,int result[]) {
    for (Node *pointer = indexList->head; pointer != NULL; pointer = pointer->next) {
       Symbol *temp = find_symbol(symbolTable, pointer->name);
       if (temp == NULL) {
           print_error("Variable '%s' not declared\n", pointer->name); //print error request line number
           return ASSEMBLE_ERROR;
        }
        if (temp->type == EXTERN) {
            result[pointer->index] = E;
        }
        else  {
            result[pointer->index] = R;
        }
        result[pointer->inedx]+= (temp->address << FIRST_BIT);;
    }
return GOOD;
}

