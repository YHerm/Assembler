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
    int line = 1;

    FILE* pre_assemble_file = fopen("<filename>.am", "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", "<filename>");
    }

    // while file not end {
    char buffer[MAX_LINE_LENGTH] = {0};
    fgets(buffer, MAX_LINE_LENGTH, file);
    line++;

    char* word = skip_spaces(buffer);
    if (*word == ';')
    {
        // skip line
    }
    else if (is_first_word_equal(word, "table") == 0)
    {
        word = skip_word(word);
        word = skip_spaces(word);
        if (*word != '\n') // add eof handle
        {
            foundError = 1;
            printf("Found error in line %d. Character appear in the same line as macro!\n", line);
        } else
        {
            // write from macro table to file
        }
    }
    else if (is_first_word_equal(word, "mcro") == 0)
    {
        word = skip_word(word);
        word = skip_spaces(word);
        // take second word as macro name
        word = skip_word(word);
        word = skip_spaces(word);
        if (*word != '\n') // add eof handle
        {
            foundError = 1;
            printf("Found error in line %d. Character appear in the same line as macro decleration!\n", line);
        }
        inMacro = 1;
    }
    else if (is_first_word_equal(word, "mcroend") == 0)
    {
        word = skip_word(word);
        word = skip_spaces(word);
        if (*word != '\n') // add eof handle
        {
            foundError = 1;
            printf("Found error in line %d. Character appear in the same line as macroend!\n", line);
        }
        inMacro = 0;
    }
    else if (inMacro && !foundError)
    {
        // macro table insert buffer
    }
    else if (!foundError)
    {
        // write buffer into file
    }

    if (buffer[MAX_LINE_LENGTH - 2] != '\n' && buffer[MAX_LINE_LENGTH - 2] != '\0')
    {
        foundError = 1;
        printf("Found error in line %d. Line exceeds length limit!\n", line);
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

int main()
{
    printf("Hello World!\n");
}
