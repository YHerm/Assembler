#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MAX_LINE_LENGTH 81

char* skip_spaces(char* str)
{
    while (*str && isspace(*str) && *str != '\n') str++;
    return str;
}

char* skip_word(char* str)
{
    while (*str && (!isspace(*str) || *str == '\n')) str++;
    return str;
}

int is_first_word_equal(char* str1, char* str2)
{
    while (*str1 && !isspace(*str1) && *str2 && !isspace(*str2))
    {
        if (*str1 != *str2) return 0;
        str1++;
        str2++;
    }
    return (*str1 == '\0' || isspace(*str1)) && (*str2 == '\0' || isspace(*str2)) ? 1 : 0;
}

FILE* pre_assemble(FILE* file)
{
    int foundError = 0;
    int inMacro = 0;
    int lineNumber = 0;
    char buffer[MAX_LINE_LENGTH] = {0};
    char* ptr;

    FILE* pre_assemble_file = fopen("<filename>.am", "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", "<filename>");
        return NULL;
    }

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        lineNumber++;

        ptr = skip_spaces(buffer);
        if (*ptr == ';')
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
        remove("<filename>.am");
        return NULL;
    }

    return pre_assemble_file;
}

int main(int argc, char* argv[])
{
    pre_assemble(fopen(argv[1], "r"));
    return 0;
}
