#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "createfiles.h"
#include "symbolutil.h"
#include "constants.h"
#include "strutil.h"
#include "conversionutil.h"

#define EXTERN_EXTENSION "ext"
#define ENTRY_EXTENSION "ent"
#define OBJECT_EXTENSION "ob"

#define NOT_FOUND 0
#define FOUND 1


/*
 * Create an entry file containing all symbols marked as entries.
 * Writes each entry name and address into the file.
 * If no entry symbols exist, no file is created.
 *
 * @param symbols   Pointer to the list of symbols.
 * @param filename  Base filename to use when creating the entry file.
 */
void create_entry_file(List* symbols, char* filename)
{
    Node* pointer; /* Pointer for symbol list */
    int has_entries = NOT_FOUND; /* Whether any entry symbol exist */
    FILE* entry_file; /*  Pointer to the entry file */
    char* full_filename; /* Full filename with extension */

    /* Check if at least one symbol is marked as entry */
    for (pointer = symbols->head; has_entries != FOUND && pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data; /* Current symbol */
        if (symb->is_entry)
        {
            has_entries = FOUND;
        }
    }
    if (has_entries == NOT_FOUND) return;

    /* Build full filename with extension and open file */
    full_filename = add_extension(filename, ENTRY_EXTENSION);
    entry_file = fopen(full_filename, "w");

    if (entry_file == NULL)
    {
        printf("Unable to create or rewrite to file %s.", filename);
        free(full_filename);
        return;
    }

    /* Write all entry symbols and their addresses to the file */
    for (pointer = symbols->head; pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data; /* Current symbol */
        if (symb->is_entry)
        {
            fprintf(entry_file, "%s %d\n", symb->name, symb->address);
        }
    }

    fclose(entry_file);
    free(full_filename);
}

/*
 * Create an extern file containing all references to external symbols.
 * For each extern symbol, writes its name and all occurrence indexes.
 * If no extern symbols exist, no file is created.
 *
 * @param symbols           Pointer to the list of symbols.
 * @param symbol_reminders  Pointer to the list of symbol references.
 * @param filename          Base filename to use when creating the extern file.
 */
void create_extern_file(List* symbols, List* symbol_reminders, char* filename)
{
    Node* pointer; /* Pointer for symbol list */
    int has_externs = NOT_FOUND; /* Whether any entry symbol exist */
    FILE* extern_file;  /*  Pointer to the extern file */
    char* full_filename; /* Full filename with extension */

    /* Check if at least one symbol is marked as extern */
    for (pointer = symbols->head; has_externs != FOUND && pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data; /* Current symbol */
        if (symb->type == EXTERN)
        {
            has_externs = FOUND;
        }
    }
    if (has_externs != FOUND) return;

    /* Build full filename with extension and open file */
    full_filename = add_extension(filename, EXTERN_EXTENSION);
    extern_file = fopen(full_filename, "w");

    if (extern_file == NULL)
    {
        printf("Unable to create or rewrite to file %s.", filename);
        free(full_filename);
        return;
    }

    /* Write extern symbols with their usage indexes */
    for (pointer = symbols->head; pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data; /* Current symbol */
        if (symb->type == EXTERN)
        {
            Node* pointer2; /* Pointer for symbol reminders */
            for (pointer2 = symbol_reminders->head; pointer2; pointer2 = pointer2->next)
            {
                SymbolReminder* reminder = pointer2->data; /* Current reminder */
                if (strcmp(reminder->name, symb->name) == 0)
                {
                    fprintf(extern_file, "%s %d\n", symb->name, reminder->index);
                }
            }
        }
    }

    fclose(extern_file);
    free(full_filename);
}

void create_object_file(int IC, int command_arr[], int DC, int memory_arr[], char* filename)
{
    char* full_filename = add_extension(filename, OBJECT_EXTENSION);
    FILE* extern_file = fopen(full_filename, "w");
    int i;

    if (extern_file == NULL)
    {
        printf("Unable to create or rewrite to file %s.", filename);
        free(full_filename);
        return;
    }

    fputs(to_4_base(IC, digits_in_base2(IC)), extern_file);
    fputs(" ", extern_file);
    fputs(to_4_base(DC, digits_in_base2(DC)), extern_file);
    fputs("\n", extern_file);

    for (i = 0; i < IC; i++)
    {
        fputs(to_4_base(i, 8), extern_file);
        fputs(" ", extern_file);
        fputs(to_4_base(command_arr[i], 10), extern_file);
        fputs("\n", extern_file);
    }

    for (i = 0; i < DC; i++)
    {
        fputs(to_4_base(i, 8), extern_file);
        fputs(" ", extern_file);
        fputs(to_4_base(memory_arr[i], 10), extern_file);
        fputs("\n", extern_file);
    }

    fclose(extern_file);
    free(full_filename);
}
