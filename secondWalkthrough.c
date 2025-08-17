#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listutil.h"
#include "errorutil.h"
#include "symbolutil.h"
#include "secondWalkthrough.h"
#include "strutil.h"


#define EXTERN 2

void Line_procces_entry(char *line, list *symbolTable, int lineNumber) {
    // line format: ".entry  LABEL"
    char *token = strtok(line, " \t");   // should be ".entry"
    if (!token || strcmp(token, ".entry") != 0) return; // not an entry line

    char *label = strtok(NULL, " \t\n"); // get the symbol name
    if (!label) {
        print_error("Entry without a label\n", lineNumber);
        return;
    }

    label = trim(label);

    // look up symbol in table
    Symbol *symb = find_symbol(symbolTable, label);
    if (!symb) {
        print_error("Entry for undefined symbol '%s'\n", lineNumber, label);
        return;
    }

    if (symb->type == EXTERN) {
        print_error("Symbol cannot be both extern and entry\n",
               lineNumber);
        return;
    }

    ///waiting for future development based on givin instruction
}

bool add_symbols_adresses(List *symbolTable, List *indexlist ,int result[]) {
    for (Node *pointer = indexList->head; pointer != NULL; pointer = pointer->next) {
       Symbol *temp = find_symbol(symbolTable, pointer->name);
       if (temp == NULL) {
           print_error("Variable '%s' not declared\n", pointer->name); //print error request line number
           return false;
        }
        result[pointer->index] = temp->address;
    }
return true;
}

