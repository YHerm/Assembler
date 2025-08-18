#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "createfiles.h"
#include "symbolutil.h"
#include "constants.h"

#define EXTERN_EXTENTION "ext"
#define ENTRY_EXTENTION "ent"


#define NOT_FOUND 0
#define FOUND 1

void create_entry_file(List *symbols, char *origin_name) {

    Symbol *symb = symbols->head;
    int has_entries = NOT_FOUND;

    for (Symbol *validity_checker = symb; validity_checker != NULL; validity_checker = validity_checker->next) {
        if (validity_checker->is_entry) {
            has_entries = FOUND;
        }
    }
    if (!has_entries) return;

    FILE *file_desc;
    char *filename = add_extension(origin_name, ENTRY_EXTENTION);
    file_desc = fopen(filename, "w");


    if (file_desc == NULL) {
        printf("Unable to create or rewrite to file %s.", origin_name);
        free(filename);
        return;
    }

    for (; symb != NULL; symb = symb->next) {
        if (symb->is_entry) {
            int placeholder = R;
            placeholder += (symb->address << FIRST_BIT_OF_ADDRESS);
            fprintf(file_desc, "%s %d\n", symb->name, placeholder);
        }
    }

    fclose(file_desc);
    free(filename);
    return;
}






void create_extern_file(List *symbols, List *symbol_reminders, char *origin_name) {

    Symbol *symb = symbols->head;
    int has_externs = NOT_FOUND;

    for (Symbol *validity_checker = symb; validity_checker != NULL; validity_checker = validity_checker->next) {
         if (validity_checker->type == EXTERN) {
                has_externs = FOUND;
            }
        }
    if (!has_externs) return;

    FILE *file_desc;
    char *filename = add_extension(origin_name, EXTERN_EXTENTION);
    file_desc = fopen(filename, "w");


    if (file_desc == NULL) {
        printf("Unable to create or rewrite to file %s.", origin_name);
        free(filename);
        return;
    }

    for (; symb != NULL; symb = symb->next) {
        if (symb->type == EXTERN) {
            for (Node *pointer = symbol_reminders->head; pointer != NULL; pointer = pointer->next) {
                if (strcmp(pointer->name, symb->name) == 0) {
                    fprintf(file_desc, "%s %d\n", symb->name, pointer->index);
                }
            }
        }
    }
    fclose(file_desc);
    free(filename);
    return;
}