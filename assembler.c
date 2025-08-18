#include <stdio.h>
#include <stdlib.h>

#include "constants.h"
#include "strutil.h"
#include "preAssembler.h"
#include "firstWalkthrough.h"
#include "secondWalkthrough.h"
#include "macroutil.h"
#include "symbolutil.h"
#include "listutil.h"
#include "createfiles.h"

void print_first_10_bits_twos_complement(int value)
{
    unsigned int masked = value & 0x3FF;
    int i;

    for (i = 9; i >= 0; i--)
    {
        unsigned int bit = (masked >> i) & 1;
        printf("%u", bit);
    }
    printf("\n");
}

void print(Symbol* symbol)
{
    printf("%s, %d, %d, %d\n", symbol->name, symbol->address, symbol->type, symbol->is_entry);
} /* delete */
void printS(SymbolReminder* symbol_reminder)
{
    printf("%s, %d\n", symbol_reminder->name, symbol_reminder->index);
} /* delete */

void free_all(List* macros, List* symbols, List* symbol_reminders, int* memory_arr, int* command_arr)
{
    for_each_node(macros, (void (*)(void*))free_macro);
    free_nodes(macros);
    for_each_node(symbols, (void (*)(void*))free_symbol);
    free_nodes(symbols);
    for_each_node(symbol_reminders, (void (*)(void*))free_symbol_reminder);
    free_nodes(symbol_reminders);

    if (memory_arr) free(memory_arr);
    if (command_arr) free(command_arr);
}

int main(int argc, char* argv[])
{
    int i, result;
    char* saved_words[] = {
        "mov", "cmp", "add", "sub", "not", "clr", "lea", "inc", "dec", "jmp", "bne", "red", "prn", "jsr",
        "rts", "stop", "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "PSW", ".data", ".string", ".mat", ".entry", ".extern",
        "data", "string", "mat", "entry", "extern"
    };
    int saved_words_count = sizeof(saved_words) / sizeof(saved_words[0]);

    if (argc < 2)
    {
        printf("Missing filename! Usage: assembler <filename>\n");
        return 1;
    }

    for (i = 1; i < argc; i++)
    {
        FILE* filePointer;
        FILE* temp;
        List macros = {NULL, NULL};
        List symbols = {NULL, NULL};
        List symbol_reminders = {NULL, NULL};
        int IC = 0, DC = 0;
        int* command_arr = NULL;
        int line_number = 0;
        int* memory_arr = NULL;
        char* filename = argv[i];
        char* fullFilename = add_extension(filename, "as");
        if (fullFilename == NULL) return 1;

        filePointer = fopen(fullFilename, "r");
        if (filePointer == NULL)
        {
            printf("Error opening file %s\n", fullFilename);
            free(fullFilename);
            continue;
        }

        printf("Opened file: %s\n", fullFilename);
        free(fullFilename);

        temp = pre_assemble(filePointer, filename, &result, &macros, saved_words, saved_words_count);
        fclose(filePointer);

        if (result != GOOD)
        {
            free_all(&macros, &symbols, &symbol_reminders, memory_arr, command_arr);
        }
        if (result == MEMORY_OR_FILE_ERROR) return 1;
        if (result == ASSEMBLE_ERROR) continue;

        filePointer = temp;

        rewind(filePointer);

        result = walkthrough(filePointer, &symbols, &macros, &IC, &command_arr, &DC, &memory_arr, saved_words, saved_words_count,
                             &symbol_reminders);

        if (result != GOOD)
        {
            free_all(&macros, &symbols, &symbol_reminders, memory_arr, command_arr);
            fclose(filePointer);
        }
        if (result == MEMORY_OR_FILE_ERROR) return 1;
        if (result == ASSEMBLE_ERROR) continue;

        printf("Symbols: \n");
        for_each_node(&symbols, (void (*)(void*))print); /* delete */
        printf("Reminders: \n");
        for_each_node(&symbol_reminders, (void (*)(void*))printS); /* delete */
        printf("Code coding (IC): %d\n", IC);
        for (line_number = 0; line_number < IC; line_number++)
        {
            print_first_10_bits_twos_complement((command_arr)[line_number]);
        }
        printf("\n");
        printf("Memory coding (DC): %d\n", DC);
        for (line_number = 0; line_number < DC; line_number++)
        {
            print_first_10_bits_twos_complement((memory_arr)[line_number]);
        }
        printf("\n");

        rewind(filePointer);

        result = walkthrough_stage_two(filePointer, &symbols, &symbol_reminders, command_arr);

        if (result != GOOD)
        {
            free_all(&macros, &symbols, &symbol_reminders, memory_arr, command_arr);
            fclose(filePointer);
        }
        if (result == MEMORY_OR_FILE_ERROR) return 1;
        if (result == ASSEMBLE_ERROR) continue;

        printf("\n");
        printf("Second: \n");
        printf("Symbols: \n");
        for_each_node(&symbols, (void (*)(void*))print); /* delete */
        printf("Reminders: \n");
        for_each_node(&symbol_reminders, (void (*)(void*))printS); /* delete */
        printf("Code coding (IC): %d\n", IC);
        for (line_number = 0; line_number < IC; line_number++)
        {
            print_first_10_bits_twos_complement((command_arr)[line_number]);
        }
        printf("\n");
        printf("Memory coding (DC): %d\n", DC);
        for (line_number = 0; line_number < DC; line_number++)
        {
            print_first_10_bits_twos_complement((memory_arr)[line_number]);
        }
        printf("\n");

        create_entry_file(&symbols, filename);
        create_extern_file(&symbols, &symbol_reminders, filename);

        free_all(&macros, &symbols, &symbol_reminders, memory_arr, command_arr);
        fclose(filePointer);
    }

    return 0;
}
