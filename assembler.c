#include <stdio.h>
#include <stdlib.h>
#include "strutil.h"
#include "preAssembler.h"
#include "firstWalkthrough.h"

int main(int argc, char *argv[]) {
    int i;
    FILE *filePointer;
    FILE *temp;

    if (argc < 2)
    {
        printf("Missing filename! Usage: assembler <filename>\n");
        return 1;
    }

    for (i = 1; i < argc; i++)
    {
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

        printf("Opened file: %s\n", fullFilename); /* assemble */
        free(fullFilename);

        temp = pre_assemble(filePointer, filename);
        fclose(filePointer);
        if (temp == NULL) return 1;
        filePointer = temp;

        rewind(filePointer);

        temp = walkthrough(filePointer, filename);
        fclose(filePointer);
        if (temp == NULL) return 1;
        filePointer = temp;

        fclose(filePointer);
    }

    return 0;
}
