#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "createfiles.h"
#include "symbolutil.h"
#include "constants.h"

#define EXTERN_EXTENTION ".ext"
#define ENTRY_EXTENTION ".ent"

static void create_entry_file(List *symbolTable, char *originName) {
    FILE *file_desc;
    Symbol *symb = symbolTable->head;
    char *filename = add_extension(originName, ENTRY_EXTENTION);
    file_desc = fopen(filename, "w");


    if (file_desc == NULL) {
        printf("Unable to create or rewrite to file %s.", originName);
        return;
    }
    if (symb == NULL) return;

    if (symb->is_entry == 1) {
        fprintf(file_desc, "%d %.7ld", symb->name, (symb->address << FIRST_BIT) + A);
    }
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
    char *filename = add_extension(originName, EXTERN_EXTENTION);
    file_desc = fopen(filename, "w");


    if (file_desc == NULL) {
        printf("Unable to create or rewrite to file %s.", originName);
        return;
    }
    if (symb == NULL) return;

    fprintf(file_desc, "%d %.7ld", symb->name, symb->address);
    while ((symb = symb->next) != NULL) {
        if(symb->type == EXTERN) {
        Node *pointer = indexlist->head;
        while ((pointer = pointer->next) != NULL) {
        if (strcmp(pointer->name, symb->name) == 0)) {
            fprintf(file_desc, "\n%s %.7ld", symb->name, pointer->index);
        }
    }
    }
    }
    fclose(file_desc);
    return;
}