#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "constants.h"
#include "errorutil.h"
#include "macroutil.h"

#define CODE 1
#define EXTERN 2
#define DATA 3

#define EXTERN_ADDRESS 0

typedef struct Symbol
{
    char* name;
    int address;
    int type;
} Symbol;

int resize_array(int** arr, int* length, int add)
{
    int* temp = realloc(*arr, (*length + add) * sizeof(int));
    if (temp == NULL)
    {
        return 0;
    }
    *arr = temp;
    (*length) += add;
    return 1;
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
int parse_number(const char* text, int* status)
{
    char* endptr; /* Pointer to the position in the string immediately following the parsed number */
    int value; /* The numeric value converted from the argument string */

    if (!text)
    {
        *status = 1;
        return -1;
    }

    value = strtol(text, &endptr, DEFAULT_RADIX);
    *status = (*text && *endptr == '\0') ? 0 : 1;
    return value;
}

Symbol* find_symbol(List* list, char* word)
{
    Node* ptr = list->head;
    while (ptr)
    {
        Symbol* symbol = ptr->data;
        if (is_first_word_equal(symbol->name, word)) return symbol;
        ptr = ptr->next;
    }
    return NULL;
}

int is_symbol_definition(const char* word)
{
    return word && word[strlen(word) - 1] == ':';
}

int is_valid_symbol(char* symbol_name, char* saved_words[], int saved_words_len, List* symbols, int line, List* macros)
{
    int count = 0;

    if (strlen(symbol_name) > MAX_SYMBOL_LENGTH)
    {
        print_error("Symbol exceed length limit", line);
        return 0;
    }
    if (!isalpha(symbol_name[0]))
    {
        print_error("Symbol must start with a letter", line);
        return 0;
    }
    if (is_first_word_in(symbol_name, saved_words, saved_words_len))
    {
        print_error("Symbol is a reserved word", line);
        return 0;
    }
    if (find_symbol(symbols, symbol_name))
    {
        print_error("Symbol already defined", line);
        return 0;
    }
    if (find_macro(macros, symbol_name))
    {
        print_error("Symbol already defined as macro", line);
        return 0;
    }
    while (symbol_name[count])
    {
        if (!isalnum(symbol_name[count]))
        {
            print_error("Symbol contains invalid character", line);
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

void clean_first_walkthrough_memory(List* list, int* command_arr, int* memory_arr)
{
    if (command_arr != NULL) free(command_arr);
    if (memory_arr != NULL) free(memory_arr);
    do_on_each_data(list, (void (*)(void*))free_symbol);
    free_list(list);
}

void* memory_file_error(int** memory_arr, List* symbols, int** command_arr, int* result)
{
    printf("Memory allocation failed\n");
    clean_first_walkthrough_memory(symbols, *command_arr, *memory_arr);
    *result = MEMORY_OR_FILE_ERROR;
    return NULL;
}

void print(Symbol* symbol)
{
    printf("%s, %d, %d\n", symbol->name, symbol->address, symbol->type);
}

int parse_mat_brackets(char** ptr, int* rows, int* cols, int line_number)
{
    int status;
    char* word;

    *ptr = skip_spaces(*ptr);

    if (**ptr != '[' || *(*ptr + 1) == ']' || *(*ptr + 1) == '[')
    {
        print_error("Misplaced bracket", line_number);
        return 0;
    }

    word = get_word_and_rest_ptr(ptr, "[");
    word = trim_whitespace(word);

    if (word[strlen(word) - 1] != ']')
    {
        print_error("Missing bracket", line_number);
        return 0;
    }
    word[strlen(word) - 1] = '\0';
    word = trim_whitespace(word);

    *rows = parse_number(word, &status);
    if (status)
    {
        print_error("Non-integer data in brackets", line_number);
        return 0;
    }

    word = get_word_and_rest_ptr(ptr, " \t\n");
    *ptr = skip_spaces(*ptr);
    if (word[strlen(word) - 1] != ']' && **ptr != ']')
    {
        print_error("Missing bracket", line_number);
        return 0;
    }
    if (**ptr == ']')
    {
        (*ptr)++;
    }
    else
    {
        word[strlen(word) - 1] = '\0';
    }

    *cols = parse_number(trim_whitespace(word), &status);
    if (status)
    {
        print_error("Non-integer data in brackets", line_number);
        return 0;
    }

    return 1;
}

int parse_mat_data(char** ptr, int size, int* memory_arr, int* DC, int line_number)
{
    int status, i;
    char* word;

    *ptr = skip_spaces(*ptr);
    if (has_2_consecutive_commas(*ptr) || is_ending_with_comma(*ptr) || **ptr == ',')
    {
        print_error("Comma misplaced", line_number);
        return 0;
    }

    word = get_argument(ptr);
    for (i = 0; i < size && word; i++)
    {
        int number = parse_number(word, &status);
        if (status)
        {
            print_error("Non-integer data", line_number);
            return 0;
        }
        if (number > MAX_VALUE || number < MIN_VALUE)
        {
            print_error("Integer exceed limits", line_number);
            return 0;
        }
        memory_arr[*DC - size + i] = number;
        word = get_argument(ptr);
    }

    for (; i < size; i++) memory_arr[*DC - size + i] = 0;

    return 1;
}


FILE* walkthrough(FILE* file, int* result, List* macros)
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
    int* command_arr = NULL;
    int* memory_arr = NULL;

    List symbols = {NULL, NULL};
    Symbol* current_symbol = NULL;

    int line_number = 0;
    char buffer[MAX_LINE_LENGTH] = {0};
    char* word = NULL;

    int found_error = 0;

    command_arr = malloc(sizeof(int));
    memory_arr = malloc(sizeof(int));
    if (command_arr == NULL || memory_arr == NULL)
    {
        return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
    }

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        int double_commas, end_with_comma;
        char* ptr = buffer;
        line_number++;

        found_error = 0;

        double_commas = has_2_consecutive_commas(buffer);
        end_with_comma = is_ending_with_comma(buffer);

        word = get_word_and_rest_ptr(&ptr, " \t\n");
        if (is_symbol_definition(word))
        {
            char* symbol_name;
            symbol_name = malloc(strlen(word));
            if (!symbol_name)
            {
                return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
            }
            strncpy(symbol_name, word, strlen(word) - 1);
            symbol_name[strlen(word) - 1] = '\0';

            word = get_word_and_rest_ptr(&ptr, " \t\n");
            if (word && (strcmp(word, ".entry") == 0 || strcmp(word, ".extern") == 0))
            {
                print_warning("Symbol define before extern/entry", line_number);
                free(symbol_name);
            }
            else if (!is_valid_symbol(symbol_name, saved_words, saved_words_len, &symbols, line_number, macros))
            {
                free(symbol_name);
                found_error = 1;
            }
            else
            {
                current_symbol = malloc(sizeof(Symbol));
                if (!current_symbol)
                {
                    free(symbol_name);
                    return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
                }

                current_symbol->name = symbol_name;
                current_symbol->address = 0; /* delete */
                current_symbol->type = 0; /* delete */

                if (!insert_node(&symbols, current_symbol))
                {
                    free_symbol(current_symbol);
                    return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
                }
            }
        }

        if (is_first_word_in(word, data_words, data_words_len))
        {
            if (current_symbol)
            {
                current_symbol->address = DC;
                current_symbol->type = DATA;
            }

            if (is_first_word_equal(word, ".data"))
            {
                ptr = skip_spaces(ptr);
                if (double_commas || end_with_comma || ptr[0] == ',')
                {
                    print_error("Comma misplaced", line_number);
                    found_error = 1;
                    continue;
                }

                word = get_argument(&ptr);
                if (!word)
                {
                    print_error("Data with no args", line_number);
                    found_error = 1;
                    continue;
                }

                while (!found_error && word)
                {
                    int status;
                    int number = parse_number(word, &status);
                    if (status)
                    {
                        print_error("Non-integer data", line_number);
                        found_error = 1;
                    }
                    else if (number > MAX_VALUE || number < MIN_VALUE)
                    {
                        print_error("Integer exceed limits", line_number);
                        found_error = 1;
                    }
                    else if (!resize_array(&memory_arr, &DC, 1))
                    {
                        return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
                    }
                    else
                    {
                        memory_arr[DC - 1] = number;
                    }
                    word = get_argument(&ptr);
                }
            }
            else if (is_first_word_equal(word, ".string"))
            {
                word = get_word_and_rest_ptr(&ptr, " \t\n");
                if (!word || word[0] != '\"' || word[strlen(word) - 1] != '\"')
                {
                    print_error("String must start and end with: \" ", line_number);
                    found_error = 1;
                    continue;
                }

                word[strlen(word) - 1] = '\0';
                word++;

                while (*word)
                {
                    if (!resize_array(&memory_arr, &DC, 1))
                    {
                        return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
                    }
                    memory_arr[DC - 1] = (int)*word;
                    word++;
                }

                if (!resize_array(&memory_arr, &DC, 1))
                {
                    return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
                }
                memory_arr[DC - 1] = '\0';
            }
            else if (is_first_word_equal(word, ".mat"))
            {
                int rows, cols, size;

                if (!parse_mat_brackets(&ptr, &rows, &cols, line_number))
                {
                    found_error = 1;
                    continue;
                }

                size = rows * cols;
                if (!resize_array(&memory_arr, &DC, size))
                {
                    return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
                }

                if (!parse_mat_data(&ptr, size, memory_arr, &DC, line_number))
                {
                    found_error = 1;
                    continue;
                }
            }
        }

        else if (is_first_word_equal(word, ".extern"))
        {
            char* symbol_name;
            word = get_word_and_rest_ptr(&ptr, " \t\n");
            if (!is_valid_symbol(word, saved_words, saved_words_len, &symbols, line_number, macros))
            {
                found_error = 1;
                continue;
            }
            if (*skip_spaces(ptr) != '\0' && *skip_spaces(ptr) != '\n')
            {
                found_error = 1;
                print_error("Extraneous text after end of line", line_number);
                continue;
            }

            symbol_name = malloc(strlen(word) + 1);
            if (!symbol_name)
            {
                return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
            }
            strncpy(symbol_name, word, strlen(word));
            symbol_name[strlen(word)] = '\0';

            current_symbol = malloc(sizeof(Symbol));
            if (!current_symbol)
            {
                free(symbol_name);
                return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
            }

            current_symbol->name = symbol_name;
            current_symbol->address = EXTERN_ADDRESS;
            current_symbol->type = EXTERN;

            if (!insert_node(&symbols, current_symbol))
            {
                free_symbol(current_symbol);
                return memory_file_error(&memory_arr, &symbols, &command_arr, &found_error);
            }
        }
    }

    do_on_each_data(&symbols, (void (*)(void*))print); /* delete */
    for (line_number = 0; line_number < DC; line_number++)
    {
        printf("%d, ", memory_arr[line_number]);
    }
    printf("\n");
    printf("%d%d\n", IC, found_error); /* delete */
    *result = ASSEMBLE_ERROR; /* make it good */
    clean_first_walkthrough_memory(&symbols, command_arr, memory_arr); /* move to after second walkthrough */
    return NULL;
}
