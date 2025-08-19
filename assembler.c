#include <stdio.h>
#include <stdlib.h>

/*
 * Assembler Project
 * -----------------
 * This program implements a two-pass assembler for a custom assembly language.
 * It takes a source `.as` file and produces the following output files:
 *   - `.ob` : Encoded machine code and data.
 *   - `.ext`: List of external symbol references.
 *   - `.ent`: List of entry symbols.
 *   - `.am`: The assembly code after macros expand.
 *
 * Processing Flow:
 * 1. Pre-Assembler Stage:
 *    - Expands macros and validates against reserved words.
 *	  - Create 'am' file with the assembly code after macros expand.
 *
 * 2. First Walkthrough:
 *    - Reads the source line by line.
 *    - Builds the symbol table and macro table.
 *    - Parses directives (.data, .string, .mat, .extern, .entry).
 *    - Encodes instructions into the command array.
 *    - Stores raw data into the memory array.
 *    - Collects symbol references for later resolution.
 *
 * 3. Second Walkthrough:
 *    - Resolves symbol addresses (including extern and entry).
 *    - Fixes instruction encodings where symbols are used.
 *
 * 4. Generates final output files (.ob, .ext, .ent).
 *
 * Key Data Structures:
 * - Symbol:
 *     Represents a label in the assembly code.
 *     Contains name, address, type (CODE, DATA, EXTERN), and entry flag.
 *
 * - Macro:
 *     Stores user-defined macros for preprocessing.
 *
 * - Node / List:
 *     Generic linked list implementation used for storing symbols,
 *     macros, and reminders of unresolved symbols.
 *
 * - Operation:
 *     Represents an instruction (opcode, valid addressing modes, etc.).
 *
 * - SymbolReminder:
 *     Used to track symbol references that must be fixed once the symbol
 *     addresses are known (after the first walkthrough).
 *
 * Error Handling:
 * - Reports errors (invalid syntax, illegal addressing, memory overflow).
 * - Stops execution if a critical memory or file error occurs.
 *
 * Return Codes:
 * - GOOD                : Success.
 * - ASSEMBLE_ERROR      : Syntax/semantic error in source code.
 * - MEMORY_OR_FILE_ERROR: Memory allocation or file access failure.
 */


#include "constants.h"
#include "strutil.h"
#include "preassembler.h"
#include "firstwalkthrough.h"
#include "secondwalkthrough.h"
#include "macroutil.h"
#include "symbolutil.h"
#include "listutil.h"
#include "filecreator.h"

/*
 * Free all allocated memory macros symbols and symbol reminders,
 * and dynamic arrays for memory and commands.
 *
 * @param macros           Pointer to macro list.
 * @param symbols          Pointer to symbol list.
 * @param symbol_reminders Pointer to symbol reminder list.
 * @param memory_arr       Dynamically allocated memory array.
 * @param command_arr      Dynamically allocated command array.
 */
void free_all(List* macros, List* symbols, List* symbol_reminders, int* memory_arr, int* command_arr)
{
    /* Free macros list */
    for_each_node(macros, (void (*)(void*))free_macro);
    free_nodes(macros);

    /* Free symbols list */
    for_each_node(symbols, (void (*)(void*))free_symbol);
    free_nodes(symbols);

    /* Free symbol reminders list */
    for_each_node(symbol_reminders, (void (*)(void*))free_symbol_reminder);
    free_nodes(symbol_reminders);

    /* Free arrays if allocated */
    if (memory_arr) free(memory_arr);
    if (command_arr) free(command_arr);
}

/*
 * Main entry point of the assembler.
 * Handles input files, runs pre-assembler, first walkthrough,
 * second walkthrough, and creates output files (.ent, .ext, .ob).
 *
 * @param argc  Number of command line arguments, argument count.
 * @param argv  Array of argument strings, argument vector.
 * @return 0 on success, 1 on fatal memory/file error.
 */
int main(int argc, char* argv[])
{
    int i, result; /* Index and Exit statues for files*/

    /* Reserved words, instructions registers and assembler directives */
    char* saved_words[] = {
        "mov", "cmp", "add", "sub", "not", "clr", "lea", "inc", "dec", "jmp", "bne", "red", "prn", "jsr",
        "rts", "stop", "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "PSW", ".data", ".string", ".mat", ".entry", ".extern",
        "data", "string", "mat", "entry", "extern"
    };
    int saved_words_count = sizeof(saved_words) / sizeof(saved_words[0]); /* Count reserved words */

    if (argc < 2)
    {
        printf("Missing filename! Usage: assembler <filename>\n");
        return MEMORY_OR_FILE_ERROR;
    }

    /* Process each input file */
    for (i = 1; i < argc; i++)
    {
        FILE* filePointer;  /* Source file pointer */
        FILE* temp; /* Temporary pointer for pre-assembled file */
        List macros = {NULL, NULL}; /* Macro list */
        List symbols = {NULL, NULL}; /* Symbol table */
        List symbol_reminders = {NULL, NULL}; /* Symbol reminder list */
        int IC = 0, DC = 0; /* Instruction counter, Data counter */
        int* command_arr = NULL; /* Dynamic array for command */
        int* memory_arr = NULL; /* Dynamic array for memory */
        char* filename = argv[i]; /* Base filename */
        char* fullFilename = add_extension(filename, "as"); /* Source file with extension */

        if (fullFilename == NULL) return MEMORY_OR_FILE_ERROR;

        filePointer = fopen(fullFilename, "r");
        if (filePointer == NULL)
        {
            printf("Error opening file %s\n", fullFilename);
            free(fullFilename);
            continue;
        }

        printf("Opened file: %s\n", fullFilename);
        free(fullFilename);

        /* Run pre-assembler */
        temp = pre_assemble(filePointer, filename, &result, &macros, saved_words, saved_words_count);
        fclose(filePointer);

        if (result != GOOD)
        {
            free_all(&macros, &symbols, &symbol_reminders, memory_arr, command_arr);
        }
        if (result == MEMORY_OR_FILE_ERROR) return MEMORY_OR_FILE_ERROR;
        if (result == ASSEMBLE_ERROR) continue;

        filePointer = temp;

        rewind(filePointer);

        /* First walkthrough phase symbols instructions and data */
        result = walkthrough(filePointer, &symbols, &macros, &IC, &command_arr, &DC, &memory_arr, saved_words, saved_words_count,
                             &symbol_reminders);

        if (result != GOOD)
        {
            free_all(&macros, &symbols, &symbol_reminders, memory_arr, command_arr);
            fclose(filePointer);
        }
        if (result == MEMORY_OR_FILE_ERROR) return MEMORY_OR_FILE_ERROR;
        if (result == ASSEMBLE_ERROR) continue;


        rewind(filePointer);

        /* Second walkthrough phase resolve symbols and fix addresses */
        result = walkthrough_stage_two(filePointer, &symbols, &symbol_reminders, command_arr);

        if (result != GOOD)
        {
            free_all(&macros, &symbols, &symbol_reminders, memory_arr, command_arr);
            fclose(filePointer);
        }
        if (result == MEMORY_OR_FILE_ERROR) return MEMORY_OR_FILE_ERROR;
        if (result == ASSEMBLE_ERROR) continue;

        /* Create output files */
        create_entry_file(&symbols, filename);
        create_extern_file(&symbols, &symbol_reminders, filename);
        create_object_file(IC, command_arr, DC, memory_arr, filename);

        /* Free memory and close file */
        free_all(&macros, &symbols, &symbol_reminders, memory_arr, command_arr);
        fclose(filePointer);
    }

    return GOOD;
}
