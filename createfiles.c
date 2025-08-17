#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "createfiles.h"
#include "symbolutil.h"
#include "constants.h"

#define EXTERN_EXTENTION '.ext'
#define ENTRY_EXTENTION '.ent'

static void create_entry_file(List *symbolTable, char *originName) {
    FILE *file_desc;
    Symbol *symb = symbolTable->head;
    char *filename = strallocat(originName, ENTRY_EXTENTION);
    file_desc = fopen(filename, "w");


    if (file_desc == NULL) {
        printf("Unable to create or rewrite to file %s.", originName);
        return;
    }
    if (symb == NULL) return;

    fprintf(file_desc, "%s %.7ld", symb->name, symb->address);
    while ((symb = symb->next) != NULL) {
        if(symb->is_entry == 1) {
        int placeholder = A;
        placeholder += (symb->address << FIRST_BIT);
        fprintf(file_desc, "\n%s %.7ld", symb->name, placeholder);
    }
    }

    fclose(file_desc);
    return;
}


static void create_extern_file(List *symbolTable, List *indexlist, char *originName) {
    FILE *file_desc;
    Symbol *symb = symbolTable->head;
    char *filename = strallocat(originName, EXTERN_EXTENTION);
    file_desc = fopen(filename, "w");


    if (file_desc == NULL) {
        printf("Unable to create or rewrite to file %s.", originName);
        return false;
    }
    if (symb == NULL) return;

    fprintf(file_desc, "%s %.7ld", symb->name, symb->address);
    while ((symb = symb->next) != NULL) {
        if(symb->type == EXTERN) {
        List *pointer = indexlist->head;
        while ((pointer = pointer->next) != NULL) {
        if(pointer->name == symb->name) {
            fprintf(file_desc, "\n%s %.7ld", symb->name, pointer->index);
        }
    }
    }
    }
    fclose(file_desc);
    return;
}