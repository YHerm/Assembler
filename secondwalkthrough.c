#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "listutil.h"
#include "errorutil.h"
#include "symbolutil.h"
#include "secondwalkthrough.h"
#include "constants.h"

#define FILE_START 0 /* The first line of the file */
#define FIRST_BIT_OF_ADDRESS 2 /* The first bit of the address representation */

/*
 * Process a line to check for and handle the ".entry" directive.
 * If the directive is found, validates the associated label and marks
 * the corresponding symbol as an entry.
 *
 * @param line         The current line of assembly code.
 * @param symbols      Pointer to the list of defined symbols.
 * @param line_number  The current line number in the source file.
 * @return GOOD if processed successfully or ASSEMBLE_ERROR on error.
 */
int line_process_entry(char* line, List* symbols, int line_number)
{
    char* first = strtok(line, " \t\n"); /* First token of the line */
    char* second = strtok(NULL, " \t\n"); /* Second token of the line */
    char* label = NULL; /* Label following ".entry" */
    Symbol* symb; /* Pointer to symbol being processed */

    /* Check if the line contains ".entry" in either the first or second token */
    if (!first || ((strcmp(first, ".entry") != 0) && (!second || strcmp(second, ".entry") != 0)))
    {
        return GOOD;
    }

    /* Determine which token is the label */
    if (second && strcmp(second, ".entry") == 0)
    {
        label = strtok(NULL, " \t\n");
    }
    else
    {
        label = second;
    }

    if (!label)
    {
        report_error("Entry without a label", line_number);
        return ASSEMBLE_ERROR;
    }

    /* Look up the symbol in the symbol table */
    symb = find_symbol(symbols, label);
    if (!symb)
    {
        report_error("Entry for undefined symbol", line_number);
        return ASSEMBLE_ERROR;
    }

    if (symb->type == EXTERN)
    {
        report_error("Symbol cannot be both extern and entry", line_number);
        return ASSEMBLE_ERROR;
    }

    symb->is_entry = 1;
    return GOOD;
}

/*
 * Resolve symbol addresses and update the command array with the correct
 * addressing values for each symbol reminder.
 *
 * @param symbols            Pointer to the symbol table.
 * @param symbol_reminders   Pointer to the list of symbol reminders.
 * @param command_arr        Array of machine code commands.
 * @return GOOD if all addresses resolved successfully or ASSEMBLE_ERROR if a symbol is missing.
 */
int add_symbols_addresses(List* symbols, List* symbol_reminders, int command_arr[])
{
    Node* pointer; /* Pointer to symbol reminders list */
    for (pointer = symbol_reminders->head; pointer != NULL; pointer = pointer->next)
    {
        SymbolReminder* current = pointer->data; /* Current reminder being processed */
        Symbol* temp = find_symbol(symbols, current->name); /* Corresponding symbol from table */
        if (temp == NULL)
        {
            report_error("Variable not declared", current->line_number);
            return ASSEMBLE_ERROR;
        }

        /* Update command array with addressing type */
        if (temp->type == EXTERN)
        {
            command_arr[current->index] = E; /* External */
        }
        else
        {
            command_arr[current->index] = R; /* Relocatable */
        }
        /* Shift the symbol address into place and add it */
        command_arr[current->index] += (temp->address << FIRST_BIT_OF_ADDRESS);
    }
    return GOOD;
}

/*
 * Perform the second stage of the assembler
 *  Processes entry commands line by line.
 *  Updates command array with correct symbol addresses.
 *
 * @param file              Input file pointer to the source code.
 * @param symbols           Pointer to the symbol table.
 * @param symbol_reminders  Pointer to the list of symbol reminders.
 * @param command_arr       Array of machine code.
 * @return GOOD if stage two succeeds or ASSEMBLE_ERROR if errors occur.
 */
int walkthrough_stage_two(FILE* file, List* symbols, List* symbol_reminders, int command_arr[])
{
    char line[MAX_LINE_LENGTH]; /* Buffer to store each line read from file */
    int line_number = FILE_START; /* Current line number */
    int success_indicator = GOOD; /* Whether any errors occurred during the stage */

    /* Process each line of the file */
    while (fgets(line, sizeof(line), file))
    {
        line_number++;
        if (line_process_entry(line, symbols, line_number) != GOOD)
        {
            success_indicator = ASSEMBLE_ERROR;
        }
    }
    /* Update symbol references with their addresses */
    if (add_symbols_addresses(symbols, symbol_reminders, command_arr) != GOOD)
    {
        success_indicator = ASSEMBLE_ERROR;
    }

    if (success_indicator != GOOD)
    {
        return ASSEMBLE_ERROR;
    }

    return GOOD;
}
