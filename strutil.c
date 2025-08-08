#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

char* add_extension(char* filename, char* extension)
{
    char* fullFilename = malloc(strlen(filename) + strlen(extension) + 2); /* 1 for null-terminator '\0', 1 for . */
    if (fullFilename == NULL)
    {
        printf("Malloc error\n");
        return NULL;
    }
    sprintf(fullFilename, "%s.%s", filename, extension);
    return fullFilename;
}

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

int is_line_empty(char *line) {
    line = skip_spaces(line);
    return *line == '\n' || *line == '\0';
}

int is_first_word_in(char* word, char* words[], int len)
{
    int i;
    for (i = 0; i < len; i++)
    {
        if (is_first_word_equal(word, words[i]))
        {
            return 1;
        }
    }
    return 0;
}