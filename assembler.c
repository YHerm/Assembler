#include <stdio.h>
#include <stdlib.h>

#include "constants.h"
#include "strutil.h"
#include "preAssembler.h"
#include "firstWalkthrough.h"
#include "macroutil.h"

int main(int argc, char* argv[])
{
    int i, result;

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

        temp = pre_assemble(filePointer, filename, &result, &macros);
        fclose(filePointer);
        if (result == MEMORY_OR_FILE_ERROR) return 1;
        if (result == ASSEMBLE_ERROR) continue;
        filePointer = temp;

        rewind(filePointer);

        result = walkthrough(filePointer, &symbols, &macros, &IC, command_arr, &DC, memory_arr);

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
