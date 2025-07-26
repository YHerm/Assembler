// EOF Handle
// Case macro creation
// Case copy macro
// Macro table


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
    int lineNumbder = 1;

    FILE* pre_assemble_file = fopen("<filename>.am", "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", "<filename>");
    }

    // while file not end {
    char buffer[MAX_LINE_LENGTH] = {0};
    fgets(buffer, MAX_LINE_LENGTH, file);
    lineNumbder++;

    char* ptr = skip_spaces(buffer);
    if (*ptr == ';')
    {
        // skip line
    }
    else if (is_first_word_equal(ptr, "table") == 0)
    {
        ptr = skip_word(ptr);
        ptr = skip_spaces(ptr);
        if (*ptr != '\n') // add eof handle
        {
            foundError = 1;
            printf("Found error in line %d. Character appear in the same line as macro!\n", lineNumbder);
        } else
        {
            fputs("<add macro>\n", pre_assemble_file);
        }
    }
    else if (is_first_word_equal(ptr, "mcro") == 0)
    {
        ptr = skip_word(ptr);
        ptr = skip_spaces(ptr);
        // take second word as macro name
        ptr = skip_word(ptr);
        ptr = skip_spaces(ptr);
        if (*ptr != '\n') // add eof handle
        {
            foundError = 1;
            printf("Found error in line %d. Character appear in the same line as macro decleration!\n", lineNumbder);
        }
        inMacro = 1;
    }
    else if (is_first_word_equal(ptr, "mcroend") == 0)
    {
        ptr = skip_word(ptr);
        ptr = skip_spaces(ptr);
        if (*ptr != '\n') // add eof handle
        {
            foundError = 1;
            printf("Found error in line %d. Character appear in the same line as macroend!\n", lineNumbder);
        }
        inMacro = 0;
    }
    else if (inMacro && !foundError)
    {
        // macro table insert buffer
    }
    else if (!foundError)
    {
        fputs(buffer, pre_assemble_file);
    }

    if (buffer[MAX_LINE_LENGTH - 2] != '\n' && buffer[MAX_LINE_LENGTH - 2] != '\0')
    {
        foundError = 1;
        printf("Found error in line %d. Line exceeds length limit!\n", lineNumbder);
        while (buffer[MAX_LINE_LENGTH - 2] != '\n' && buffer[MAX_LINE_LENGTH - 2] != '\0')
        {
            memset(buffer, '\0', MAX_LINE_LENGTH);
            fgets(buffer, MAX_LINE_LENGTH, file);
        }
    }

    fgets(buffer, MAX_LINE_LENGTH, file);
   // } while end

    return pre_assemble_file;
}

int main(int argc, char* argv[])
{
    pre_assemble(fopen(argv[1], "r"));
}
