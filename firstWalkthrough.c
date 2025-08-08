#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"

FILE* walkthrough(FILE* file, char* filename)
{
    int IC = 0, DC = 0;

    char* fullFilename = add_extension(filename, "o");
    FILE* pre_assemble_file = fopen(fullFilename, "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", fullFilename);
        return NULL;
    }


}
