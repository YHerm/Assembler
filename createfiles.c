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

#define BITS_FOR_ADDRESS 8
#define BITS_FOR_VALUE 10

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
        printf("Unable to create or rewrite to file %s.\n", filename);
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
    FILE* extern_file; /*  Pointer to the extern file */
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
        printf("Unable to create or rewrite to file %s.\n", filename);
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

int write_two_four_base_words(FILE* object_file, int first_value, int second_value, int first_bits, int second_bits)
{
    char* four_base_word;

    four_base_word = to_four_base(first_value, first_bits);
    if (!four_base_word)
    {
        return MEMORY_OR_FILE_ERROR;
    }
    fputs(four_base_word, object_file);
    free(four_base_word);
    fputs(" ", object_file);

    four_base_word = to_four_base(second_value, second_bits);
    if (!four_base_word)
    {
        return MEMORY_OR_FILE_ERROR;
    }
    fputs(four_base_word, object_file);
    free(four_base_word);
    fputs("\n", object_file);

    return GOOD;
}

void clean_file_memory(char* full_filename, FILE* file)
{
    fclose(file);
    remove(full_filename);
}

void create_object_file(int IC, int command_arr[], int DC, int memory_arr[], char* filename)
{
    char* full_filename = add_extension(filename, OBJECT_EXTENSION);
    FILE* object_file = fopen(full_filename, "w");
    int i;
    int result;

    if (object_file == NULL)
    {
        printf("Unable to create or rewrite to file %s.\n", filename);
        free(full_filename);
        return;
    }

    result = write_two_four_base_words(
        object_file,
        IC,
        DC,
        get_number_of_bits(IC),
        get_number_of_bits(DC)
    );
    if (result == MEMORY_OR_FILE_ERROR)
    {
        printf("Memory allocation failed.");
        clean_file_memory(full_filename, object_file);
        return;
    }

    for (i = 0; i < IC; i++)
    {
        result = write_two_four_base_words(object_file, i, command_arr[i], BITS_FOR_ADDRESS, BITS_FOR_VALUE);
        if (result == MEMORY_OR_FILE_ERROR)
        {
            printf("Memory allocation failed.");
            clean_file_memory(full_filename, object_file);
            return;
        }
    }

    for (i = 0; i < DC; i++)
    {
        result = write_two_four_base_words(object_file, i, memory_arr[i], BITS_FOR_ADDRESS, BITS_FOR_VALUE);
        if (result == MEMORY_OR_FILE_ERROR)
        {
            printf("Memory allocation failed.");
            clean_file_memory(full_filename, object_file);
            return;
        }
    }

    clean_file_memory(full_filename, object_file);
}
