#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
    int i;
    FILE *filePointer;

    if (argc < 2)
    {
        printf("Usage: assembler <filename>\n");
        return 1;
    }

    for (i = 1; i < argc; i++)
    {
        char* fullFilename = malloc(strlen(argv[i]) + strlen(".as") + 1);
        if (fullFilename == NULL)
        {
            printf("Malloc error\n");
            return 1;
        }
        sprintf(fullFilename, "%s.as", argv[i]);

        filePointer = fopen(fullFilename, "r");
        if (filePointer == NULL)
        {
            printf("Error opening file %s\n", fullFilename);
            free(fullFilename);
            continue;
        }

        printf("Opened file: %s\n", fullFilename);
        free(fullFilename);
        fclose(filePointer);
    }

    return 0;
}
