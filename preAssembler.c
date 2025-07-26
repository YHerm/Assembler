#include <stdio.h>
#include <string.h>
#include "strutil.h"

#define MAX_LINE_LENGTH 81

FILE* pre_assemble(FILE* file, char* filename)
{
    int foundError = 0;
    int inMacro = 0;
    int lineNumber = 0;
    char buffer[MAX_LINE_LENGTH] = {0};
    char* ptr;

    char* fullFilename = add_extension(filename, "am");

    FILE* pre_assemble_file = fopen(fullFilename, "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", fullFilename);
        return NULL;
    }

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        lineNumber++;

        ptr = skip_spaces(buffer);
        if (*ptr == ';' || *ptr == '\n' || *ptr == '\0')
        {
            /* skip line */
        }
        else if (is_first_word_equal(ptr, "table"))
        {
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
            if (*ptr != '\n' && *ptr != '\0')
            {
                foundError = 1;
                printf("Found error in line %d: Unexpected characters after macro keyword!\n", lineNumber);
            }
            else
            {
                fputs("<add macro>\n", pre_assemble_file);
            }
        }
        else if (is_first_word_equal(ptr, "mcro"))
        {
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
            /* take second word as macro name */
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
            if (*ptr != '\n' && *ptr != '\0')
            {
                foundError = 1;
                printf("Found error in line %d: Character appear in the same line as macro declaration!\n", lineNumber);
            }
            inMacro = 1;
        }
        else if (is_first_word_equal(ptr, "mcroend"))
        {
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
            if (*ptr != '\n' && *ptr != '\0')
            {
                foundError = 1;
                printf("Found error in line %d: Character appear in the same line as macroend!\n", lineNumber);
            }
            inMacro = 0;
        }
        else if (inMacro && !foundError)
        {
            /* macro table insert buffer */
        }
        else if (!foundError)
        {
            fputs(buffer, pre_assemble_file);
        }

        if (strchr(buffer, '\n') == NULL && !feof(file))
        {
            foundError = 1;
            printf("Found error in line %d: Line exceeds length limit!\n", lineNumber);
            while (strchr(buffer, '\n') == NULL && !feof(file))
            {
                memset(buffer, '\0', MAX_LINE_LENGTH);
                fgets(buffer, MAX_LINE_LENGTH, file);
            }
        }

        memset(buffer, '\0', MAX_LINE_LENGTH);
    }

    if (foundError)
    {
        remove(fullFilename);
        return NULL;
    }

    return pre_assemble_file;
}