#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/*
 * Allocate a new string by appending an extension to a filename.
 * Uses malloc(), caller must free(). Example: "file" + "txt" -> "file.txt".
 */
char* add_extension(char* filename, char* extension)
{
    /* Char pointer to contain the full name to return */
    char* fullFilename = malloc(strlen(filename) + strlen(extension) + 2); /* 1 for null-terminator '\0', 1 for . */
    if (!fullFilename)
    {
        printf("Memory allocation failed\n");
        return NULL;
    }
    sprintf(fullFilename, "%s.%s", filename, extension);
    return fullFilename;
}

/*
 * Advance pointer until first non-space character (excluding '\n').
 */
char* skip_spaces(char* str)
{
    while (*str && isspace(*str) && *str != '\n') str++;
    return str;
}

/*
 * Advance pointer until the end of the first word.
 * Word = continuous sequence of non-space characters.
 */
char* skip_word(char* str)
{
    while (*str && (!isspace(*str) || *str == '\n')) str++;
    return str;
}

/*
 * Remove leading/trailing spaces from a string.
 * Modifies the buffer by inserting '\0' at the new end.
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
 * Compare if the first words of two strings are equal.
 */
int is_first_word_equal(char* str1, char* str2)
{
    while (*str1 && !isspace(*str1) && *str2 && !isspace(*str2))
    {
        if (*str1 != *str2) return 0;
        str1++;
        str2++;
    }
    return (*str1 == '\0' || isspace(*str1)) && (*str2 == '\0' || isspace(*str2));
}

/*
 * Returns if the first string starts with the second string.
 *
 * @param str1 First string.
 * @param str2 Second string.
 * @return 1 if first word starts with the second, 0 otherwise.
 */
int is_first_word_start_with(char* str1, char* str2) {
    while (*str1 && !isspace(*str1) && *str2 && !isspace(*str2))
    {
        if (*str1 != *str2) return 0;
        str1++;
        str2++;
    }
    return (*str2 == '\0' || isspace(*str2));
}

/*
 * Check if the first word of `word` matches any entry's first word in `words[]`.
 */
int is_first_word_in(char* word, char* words[], int words_count)
{
    int i;
    for (i = 0; i < words_count; i++)
    {
        if (is_first_word_equal(word, words[i]))
        {
            return 1;
        }
    }
    return 0;
}

/*
 * Return 1 if the line has only whitespace/newline, otherwise 0.
 */
int is_line_empty(char* line)
{
    line = skip_spaces(line);
    return *line == '\n' || *line == '\0';
}

/*
 * Detect two consecutive commas, ignoring spaces in between.
 */
int has_2_consecutive_commas(char* line)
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
 * Return 1 if last non-space character is a comma.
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

/*
 * Return 1 if character `c` is in the given null-terminated set `chars[]`.
 */
int is_in(char c, char chars[])
{
    while (*chars)
    {
        if (*chars == c) return 1;
        chars++;
    }
    return 0;
}

/*
 * Extract next word from *line, splitting by delimiters in chars_to_skip.
 * Replaces delimiter with '\0' and advances *line to next position.
 */
char* get_word_and_rest_ptr(char** line, char chars_to_skip[])
{
    char* start = *line; /* Pointer to the start of the returned word (current start after 'chars_to_skip') */
    char* end; /* Pointer to the end of the returned word (first char after word that is in 'chars_to_skip') */

    if (*line == NULL || (*line)[0] == '\0') return NULL;

    while (*start && is_in(*start, chars_to_skip))
    {
        start++;
    }

    if (*start == '\0')
    {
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
 * Parse integer from string using given base (strtol).
 * Sets *status = 0 if valid, 1 if invalid.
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
