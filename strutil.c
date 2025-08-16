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

/*
 * Checks if there are two commas in a row (ignoring spaces) anywhere in the line.
 * Returns SUCCESS if found, otherwise FAIL.
 */
int has_2_consecutive_commas(const char* line)
{
    int i;
    int comma_count = 0; /* Counter for the number of commas found in a row */
    for (i = 0; i < strlen(line); i++)
    {
        if (line[i] == ',')
        {
            comma_count++;
        }
        else if (comma_count == 2)
        {
            return 1;
        }
        else if (!isspace(line[i]))
        {
            comma_count = 0;
        }
    }
    return 0;
}

/*
 * Removes leading and trailing whitespace from a string.
 * Returns a pointer to the trimmed string (the original string is modified).
 */
char* trim_whitespace(char* line)
{
    char* line_end; /* Pointer to the end of the given line */

    line = skip_spaces(line);

    line_end = line + strlen(line) - 1;
    while (line_end > line && isspace(*line_end)) line_end--;

    *(line_end + 1) = '\0';

    return line;
}

/*
 * Checks if the line ends with a comma (ignoring spaces).
 * Returns SUCCESS if it does, otherwise FAIL.
 */
int is_ending_with_comma(char* line)
{
    line = trim_whitespace(line);
    if (line[strlen(line) - 1] == ',')
    {
        return 1;
    }
    return 0;
}

int is_in(char c, char chars[])
{
    while (*chars)
    {
        if (*chars == c) return 1;
        chars++;
    }
    return 0;
}

char* get_word_and_rest_ptr(char** line, char chars_to_skip[])
{
    char* start = *line;
    char* end;

    if (*line == NULL || (*line)[0] == '\0') return NULL;

    while (*start && is_in(*start, chars_to_skip))
    {
        start++;
    }

    if (*start == '\0') {
        *line = start;
        return NULL;
    }

    end = start;

    while (*end && !is_in(*end, chars_to_skip))
    {
        end++;
    }

    if (*end != '\0')
    {
        *end = '\0';
        *line = end + 1;
    }
    else
    {
        *line = end;
    }

    return start;
}

/*
 * Returns the next argument in the line, split by commas.
 * It also trims whitespace around the argument.
 * Returns NULL when there are no more arguments left.
 */
char* get_argument(char** ptr)
{
    char* arg = get_word_and_rest_ptr(ptr, ","); /* Extracts the next argument from the input by splitting at commas */
    return arg ? trim_whitespace(arg) : NULL;
}

/*
 * Converts a string to a double. Sets *result to SUCCESS if it's a valid number, otherwise FAIL.
 * Returns the parsed number (or 0 if invalid).
 */
int parse_number(const char* text, int* status, int base)
{
    char* endptr; /* Pointer to the position in the string immediately following the parsed number */
    int value; /* The numeric value converted from the argument string */

    if (!text)
    {
        *status = 1;
        return -1;
    }

    value = strtol(text, &endptr, base);
    *status = (*text && *endptr == '\0') ? 0 : 1;
    return value;
}
//maybe a duplicate
char* trim(char *str) {
    while (isspace(*str)) str++;
    if (*str == 0) return str;
    char *end = str + strlen(str) - 1;
    while (end > str && isspace(*end)) *end-- = 0;
    return str;
}

