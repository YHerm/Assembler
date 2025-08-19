#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbolutil.h"
#include "constants.h"
#include "strutil.h"
#include "conversionutil.h"

#define EXTERN_EXTENSION "ext"
#define ENTRY_EXTENSION "ent"
#define OBJECT_EXTENSION "ob"

/* Binary representation for whether a wanted attribute was found */
#define NOT_FOUND 0 /* The attribute wasnt found */
#define FOUND 1 /* The attribute was found */

#define BITS_FOR_ADDRESS 8 /* Number of bits to represent an address in object file */
#define BITS_FOR_VALUE 10 /* Number of bits to represent a value in object file */

/*
 * Opens a file with the given filename and extension.
 *
 * @param filename   Base filename.
 * @param extension  Extension to add.
 * @param mode       Mode for file opening.
 * @return Pointer to the opened file or NULL on failure.
 */
FILE* open_file(char* filename, char* extension, char* mode)
{
    char* full_filename = add_extension(filename, extension); /* Full filename with extension */
    FILE* file; /* File pointer */

    if (!full_filename)
    {
        printf("Memory allocation failed.");
        return NULL;
    }

    file = fopen(full_filename, mode);
    free(full_filename);

    if (!file)
    {
        printf("Unable to create file %s.\n", filename);
        return NULL;
    }

    return file;
}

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

    entry_file = open_file(filename, ENTRY_EXTENSION, "w");
    if (!entry_file) return;

    /* Write all entry symbols and their addresses to the file */
    for (pointer = symbols->head; pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data; /* Current symbol */
        if (symb->is_entry)
        {
            char* four_base = to_four_base(symb->address, get_number_of_bits(symb->address));
            /* word contains address in 4 base */
            if (!four_base) /* Memory error */
            {
                printf("Memory allocation failed");
                return;
            }
            fprintf(entry_file, "%s %s\n", symb->name, four_base);
            free(four_base);
        }
    }

    fclose(entry_file);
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

    extern_file = open_file(filename, EXTERN_EXTENSION, "w");
    if (!extern_file) return;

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
                    /* index of symbol usage in actual memory and not relative to the program */
                    int index_after_memory_addition = reminder->index + MEMORY_START_ADDRESS;
                    /* word contains index in 4 base */
                    char* four_base = to_four_base(index_after_memory_addition, get_number_of_bits(index_after_memory_addition));
                    if (!four_base) /* Memory error */
                    {
                        printf("Memory allocation failed");
                        return;
                    }
                    fprintf(extern_file, "%s %s\n", symb->name, four_base);
                    free(four_base);
                }
            }
        }
    }

    fclose(extern_file);
}

/*
 * Write two numbers in base 4 abcd format into the object file.
 *
 * @param object_file Pointer to the object file.
 * @param first_value First integer value to encode.
 * @param second_value Second integer value to encode.
 * @param first_bits Number of bits to use for first_value.
 * @param second_bits Number of bits to use for second_value.
 * @return GOOD if successful or MEMORY_OR_FILE_ERROR on failure.
 */
int write_two_four_base_words(FILE* object_file, int first_value, int second_value, int first_bits, int second_bits)
{
    char* four_base_word; /* Encoded word buffer */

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

/*
 * Creates an object file that contains
 *   Instruction count and Data count.
 *   Encoded to abcd format instruction words.
 *   Encoded to abcd format data words.
 *
 * @param IC          Instruction counter size.
 * @param command_arr Array of instruction words.
 * @param DC          Data counter size.
 * @param memory_arr  Array of data words.
 * @param filename    Base filename.
 */
void create_object_file(int IC, int command_arr[], int DC, int memory_arr[], char* filename)
{
    int i;
    int result; /* Status code of write operations */


    FILE* object_file = open_file(filename, OBJECT_EXTENSION, "w"); /* Create object file */
    if (!object_file) return;

    /* Write IC and DC as the first line */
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
        fclose(object_file);
        return;
    }

    /* Write all instruction words */
    for (i = 0; i < IC; i++)
    {
        result = write_two_four_base_words(object_file, i + MEMORY_START_ADDRESS, command_arr[i], BITS_FOR_ADDRESS,
                                           BITS_FOR_VALUE);
        if (result == MEMORY_OR_FILE_ERROR)
        {
            printf("Memory allocation failed.");
            fclose(object_file);
            return;
        }
    }

    /* Write all data words */
    for (i = 0; i < DC; i++)
    {
        result = write_two_four_base_words(object_file, i + MEMORY_START_ADDRESS + IC, memory_arr[i], BITS_FOR_ADDRESS,
                                           BITS_FOR_VALUE);
        if (result == MEMORY_OR_FILE_ERROR)
        {
            printf("Memory allocation failed.");
            fclose(object_file);
            return;
        }
    }

    fclose(object_file);
}
