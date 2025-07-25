#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char* add_extension(char* filename, char* extension)
{
    char* fullFilename = malloc(strlen(filename) + strlen(extension) + 1);
    if (fullFilename == NULL)
    {
        printf("Malloc error\n");
        return NULL;
    }
    sprintf(fullFilename, "%s.%s", filename, extension);
    return fullFilename;
}

int main(int argc, char *argv[]) {
    int i;
    FILE *filePointer;

    if (argc < 2)
    {
        printf("Missing filename! Usage: assembler <filename>\n");
        return 1;
    }

    for (i = 1; i < argc; i++)
    {
        char* fullFilename = add_extension(argv[i], "as");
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
        fclose(filePointer);
    }

    return 0;
}
