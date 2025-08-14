#include <ctype.h>
#include <stdio.h>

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
    if (*line == NULL || (*line)[0] == '\0') return NULL;

    char* start = *line;
    char* end;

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

int main() {
    printf("%d", 1<<4);
    return 0;
}