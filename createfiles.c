#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "createfiles.h"
#include "symbolutil.h"
#include "constants.h"
#include "strutil.h"

#define EXTERN_EXTENSION "ext"
#define ENTRY_EXTENSION "ent"
#define OBJECT_EXTENSION "ob"

#define NOT_FOUND 0
#define FOUND 1

void create_entry_file(List* symbols, char* filename)
{
    Node* pointer;
    int has_entries = NOT_FOUND;
    FILE* entry_file;
    char* full_filename;

    for (pointer = symbols->head; has_entries != FOUND && pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data;
        if (symb->is_entry)
        {
            has_entries = FOUND;
        }
    }
    if (has_entries == NOT_FOUND) return;


    full_filename = add_extension(filename, ENTRY_EXTENSION);
    entry_file = fopen(full_filename, "w");

    if (entry_file == NULL)
    {
        printf("Unable to create or rewrite to file %s.", filename);
        free(full_filename);
        return;
    }


    for (pointer = symbols->head; pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data;
        if (symb->is_entry)
        {
            int define_address = symb->address;
            fprintf(entry_file, "%s %d\n", symb->name, define_address);
        }
    }

    fclose(entry_file);
    free(full_filename);
}

void create_extern_file(List* symbols, List* symbol_reminders, char* filename)
{
    Node* pointer;
    int has_externs = NOT_FOUND;
    FILE* extern_file;
    char* full_filename;

    for (pointer = symbols->head; has_externs != FOUND && pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data;
        if (symb->type == EXTERN)
        {
            has_externs = FOUND;
        }
    }
    if (has_externs != FOUND) return;


    full_filename = add_extension(filename, EXTERN_EXTENSION);
    extern_file = fopen(full_filename, "w");

    if (extern_file == NULL)
    {
        printf("Unable to create or rewrite to file %s.", filename);
        free(full_filename);
        return;
    }


    for (pointer = symbols->head; pointer; pointer = pointer->next)
    {
        Symbol* symb = pointer->data;
        if (symb->type == EXTERN)
        {
            Node* pointer2;
            for (pointer2 = symbol_reminders->head; pointer2; pointer2 = pointer2->next)
            {
                SymbolReminder* reminder = pointer2->data;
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

char* to_4_base(int value, int bits)
{
    static const char letters[4] = {'a', 'b', 'c', 'd'};
    int masked_value = value & ((1 << bits) - 1); /* keep only lowest 'bits' */
    int i;
    int digits = bits / 2;
    char* output = malloc(digits + 1); /* +1 for null terminator */

    if (!output) return NULL; /* malloc failed */

    for (i = 0; i < digits; i++)
    {
        unsigned int digit = (masked_value >> (bits - 2 - i * 2)) & 0x3;
        output[i] = letters[digit];
    }
    output[digits] = '\0'; /* terminate string */
    return output;
}

int digits_in_base2(unsigned int value)
{
    int digits = 0;
    do
    {
        value /= 2;
        digits++;
    } while (value > 0);
    return digits;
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
