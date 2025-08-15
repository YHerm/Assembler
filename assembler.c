#include <stdio.h>
#include <stdlib.h>

#include "constants.h"
#include "strutil.h"
#include "preAssembler.h"
#include "firstWalkthrough.h"
#include "macroutil.h"
#include "listutil.h"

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
        if (result == MEMORY_OR_FILE_ERROR) return 1;
        if (result == ASSEMBLE_ERROR) continue;
        filePointer = temp;

        rewind(filePointer);

        result = walkthrough(filePointer, &symbols, &macros, &IC, command_arr, &DC, memory_arr, saved_words, saved_words_count,
         &symbol_reminders);

        do_on_each_data(&macros, (void (*)(void*))free_macro);
        free_list(&macros);

        if (result != GOOD) fclose(filePointer);
        if (result == MEMORY_OR_FILE_ERROR) return 1;
        if (result == ASSEMBLE_ERROR) continue;

        rewind(filePointer);

        fclose(filePointer);
    }

    return 0;
}
