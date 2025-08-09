#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "constants.h"

#define CODE 1
#define EXTERN 2
#define DATA 3

typedef struct Symbol
{
    char* name;
    int address;
    int type;
} Symbol;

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

    while (isspace(*line)) line++;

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

/*
 * Returns the next argument in the line, split by commas.
 * It also trims whitespace around the argument.
 * Returns NULL when there are no more arguments left.
 */
char* get_argument()
{
    char* argument = strtok(NULL, ","); /* Extracts the next argument from the input by splitting at commas */
    if (argument != NULL)
    {
        printf("%s\n", argument);
        argument = trim_whitespace(argument);
    }
    return argument;
}

/*
 * Converts a string to a double. Sets *result to SUCCESS if it's a valid number, otherwise FAIL.
 * Returns the parsed number (or 0 if invalid).
 */
double get_number(char* argument, int* result)
{
    char* after_num; /* Pointer to the position in the string immediately following the parsed number */
    double number = -1; /* The numeric value converted from the argument string */

    if (argument == NULL)
    {
        *result = 1;
        return number;
    }

    number = strtod(argument, &after_num);
    if (*argument != '\0' && *after_num == '\0')
    {
        *result = 0;
    }
    else
    {
        *result = 1;
    }
    return number;
}

Symbol* get_symbol_if_in_list(List* list, char* word)
{
    Node* ptr = list->head;
    while (ptr != NULL)
    {
        Symbol* symbol = ptr->data;
        if (is_first_word_equal(symbol->name, word))
        {
            return symbol;
        }
        ptr = ptr->next;
    }
    return NULL;
}

int is_symbol(char* word)
{
    return word[strlen(word) - 1] == ':';
}

int is_valid_symbol(char* symbol_name, char* saved_words[], int saved_words_len, List* symbol_list, int line_number)
{
    int count = 0;

    if (strlen(symbol_name) > MAX_SYMBOL_LENGTH)
    {
        printf("Found error in line %d: Symbol must be %d or less characters!\n", line_number, MAX_SYMBOL_LENGTH);
        return 0;
    }
    if (!isalpha(symbol_name[0]))
    {
        printf("Found error in line %d: Symbol must start with an 'abc' character!\n", line_number);
        return 0;
    }
    if (is_first_word_in(symbol_name, saved_words, saved_words_len))
    {
        printf("Found error in line %d: Symbol cannot be a saved word!\n", line_number);
        return 0;
    }
    if (get_symbol_if_in_list(symbol_list, symbol_name) != NULL)
    {
        printf("Found error in line %d: Symbol already defined!\n", line_number);
        return 0;
    }
    while (symbol_name[count])
    {
        if (!isdigit(symbol_name[count]) && !isalpha(symbol_name[count]))
        {
            printf("Found error in line %d: Symbol can't contain characters that are not 'abc' or digits!\n", line_number);
            return 0;
        }
        count++;
    }
    return 1;
}

void free_symbol(Symbol* symbol)
{
    free(symbol->name);
    free(symbol);
}

void print(Symbol* symbol)
{
    printf("%s, %d, %d\n", symbol->name, symbol->address, symbol->type);
}

FILE* walkthrough(FILE* file, int* result)
{
    char* data_words[] = {".data", ".string", ".mat"};
    int data_words_len = sizeof(data_words) / sizeof(data_words[0]);
    char* saved_words[] = {
        "mov", "cmp", "add", "sub", "not", "clr", "lea", "inc", "dec", "jmp", "bne", "red", "prn", "jsr",
        "rts", "stop", "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "PSW", ".data", ".string", ".mat", ".entry", ".extern",
        "data", "string", "mat", "entry", "extern"
    };
    int saved_words_len = sizeof(saved_words) / sizeof(saved_words[0]);
    int IC = 0, DC = 0;
    int line_number = 0;
    char buffer[MAX_LINE_LENGTH] = {0};
    char* word;
    List symbol_list = {NULL, NULL};
    Symbol* current_symbol = NULL;
    int found_error = 0;

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        int has_double_commas, end_with_comma;
        line_number++;

        has_double_commas = has_2_consecutive_commas(buffer);
        end_with_comma = is_ending_with_comma(buffer);

        word = strtok(buffer, " \t\n");

        if (is_symbol(word))
        {
            char* symbol_name;
            symbol_name = malloc(strlen(word));
            if (!symbol_name)
            {
                printf("Memory allocation failed\n");
                /* clean */
                *result = MEMORY_OR_FILE_ERROR;
                return NULL;
            }
            strncpy(symbol_name, word, strlen(word) - 1);
            symbol_name[strlen(word) - 1] = '\0';

            if (is_valid_symbol(symbol_name, saved_words, saved_words_len, &symbol_list, line_number))
            {
                /* find if next word entry or extern */
                word = strtok(NULL, " \t\n");
                if (strcmp(word, ".entry") == 0 || strcmp(word, ".extern") == 0)
                {
                    printf("Found warning in line %d: Symbol define before extern/entry!\n", line_number);
                }
                else
                {
                    current_symbol = malloc(sizeof(Symbol));
                    if (!current_symbol)
                    {
                        printf("Memory allocation failed\n");
                        /* clean */
                        *result = MEMORY_OR_FILE_ERROR;
                        return NULL;
                    }
                    current_symbol->name = symbol_name;
                    current_symbol->address = 0; /* delete */
                    current_symbol->type = 0; /* delete */
                    if (!insert_node(&symbol_list, current_symbol))
                    {
                        printf("Memory allocation failed\n");
                        /* clean */
                        *result = MEMORY_OR_FILE_ERROR;
                        return NULL;
                    }
                }
            }
            else found_error = 1;
        }

        if (!found_error && is_first_word_in(word, data_words, data_words_len))
        {
            double number;
            int arg_result;
            if (current_symbol != NULL)
            {
                current_symbol->address = DC;
                current_symbol->type = DATA;
            }

            if (is_first_word_equal(word, ".data"))
            {
                if (has_double_commas || end_with_comma)
                {
                    printf("Found error in line %d: Comma misplaced!\n", line_number);
                    found_error = 1;
                }
                else
                {
                    word = strtok(NULL, " \t\n");
                    if (word[0] == ',')
                    {
                        printf("Found error in line %d: Comma misplaced!\n", line_number);
                        found_error = 1;
                    }
                    else
                    {
                        while (word)
                        {
                            number = get_number(word, &arg_result);
                            if (arg_result == 1)
                            {
                                printf("Found error in line %d: Character who is not a number in data!\n", line_number);
                                found_error = 1;
                            } else printf("%f\n", number);
                            word = get_argument();
                        }
                    }

                    /* find number
                     code number to array
                    find comma or end */
                }
            }
        } /* code each type of data */
        /* entry\extern */
        /* code line finding and code */
        found_error = 0;
    }
    do_on_each_data(&symbol_list, (void (*)(void*))print); /* delete */
    printf("%d%d\n", IC, found_error); /* delete */
    *result = ASSEMBLE_ERROR; /* make it good */
    /* clean */
    return NULL;
}
