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

#define IMMEDIATE 0
#define DIRECT 1
#define MAT 2
#define REGISTER 3

#define A 0
#define E 1
#define R 2


#define OPERATIONS_COUNT 16

typedef struct Operation
{
    char* name;
    int opcode;
    int src_count;
    int* src_options;
    int dst_count;
    int* dst_options;
} Operation;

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

Operation* find_operation(Operation operations[], int operations_count, char* word)
{
    int i;
    for (i = 0; i < operations_count; i++)
    {
        if (is_first_word_equal(operations[i].name, word))
        {
            return &operations[i];
        }
    }
    return NULL;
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

Symbol* find_symbol(List* symbols, char* word)
{
    Node* ptr = symbols->head;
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

int is_valid_number_parse(char* word, int line_number, int* number, int max_value)
{
    int status;
    *number = parse_number(word, &status);
    if (status)
    {
        print_error("Non-integer data", line_number);
        return 0;
    }
    if (*number > max_value || *number < -max_value - 1)
    {
        print_error("Integer exceed limits", line_number);
        return 0;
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

int parse_mat_brackets(char** ptr, char** first_word, char** second_word, int line_number)
{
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

    *first_word = word;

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

    *second_word = word;

    return 1;
}

int parse_mat_data(char** ptr, int size, int* memory_arr, int* DC, int line_number)
{
    int i;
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
        int number;
        if (!is_valid_number_parse(word, line_number, &number, MAX_DATA_VALUE))
        {
            return 0;
        }
        memory_arr[*DC - size + i] = number;
        word = get_argument(ptr);
    }

    for (; i < size; i++) memory_arr[*DC - size + i] = 0;

    return 1;
}

int get_address_option(char* word, char* registers[], int registers_count)
{
    if (word[0] == '#')
        return IMMEDIATE;
    if (is_first_word_in(word, registers, registers_count))
        return REGISTER;
    if (strchr(word, '['))
        return MAT;
    return DIRECT;
}

int get_cell_num_by_address_option(int address_option)
{
    return address_option == MAT ? 2 : 1;
}


void print_first_10_bits_twos_complement(int value) {
    unsigned int masked = value & 0x3FF;
    int i;

    for (i = 9; i >= 0; i--) {
        unsigned int bit = (masked >> i) & 1;
        printf("%u", bit);
    }
    printf("\n");
}

FILE* walkthrough(FILE* file, int* result, List* macros)
{
    char* data_words[] = {".data", ".string", ".mat"};
    int data_words_count = sizeof(data_words) / sizeof(data_words[0]);

    char* registers[] = {"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7"};
    int registers_count = sizeof(registers) / sizeof(registers[0]);

    char* saved_words[] = {
        "mov", "cmp", "add", "sub", "not", "clr", "lea", "inc", "dec", "jmp", "bne", "red", "prn", "jsr",
        "rts", "stop", "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "PSW", ".data", ".string", ".mat", ".entry", ".extern",
        "data", "string", "mat", "entry", "extern"
    };
    int saved_words_count = sizeof(saved_words) / sizeof(saved_words[0]);

    int IC = 0, DC = 0;
    int* command_arr = NULL;
    int* memory_arr = NULL;

    List symbols = {NULL, NULL};

    int line_number = 0;
    char buffer[MAX_LINE_LENGTH] = {0};
    char* word = NULL;

    int found_error = 0;

    int all_address_options[4] = {IMMEDIATE, DIRECT, MAT, REGISTER};
    int all_address_options_except_immediate[3] = {DIRECT, MAT, REGISTER};
    int direct_and_mat[2] = {DIRECT, MAT};

    Operation operations[OPERATIONS_COUNT];

    operations[0].name = "mov";
    operations[0].opcode = 0;
    operations[0].src_count = 4;
    operations[0].src_options = all_address_options;
    operations[0].dst_count = 3;
    operations[0].dst_options = all_address_options_except_immediate;

    operations[1].name = "cmp";
    operations[1].opcode = 1;
    operations[1].src_count = 4;
    operations[1].src_options = all_address_options;
    operations[1].dst_count = 4;
    operations[1].dst_options = all_address_options;

    operations[2].name = "add";
    operations[2].opcode = 2;
    operations[2].src_count = 4;
    operations[2].src_options = all_address_options;
    operations[2].dst_count = 3;
    operations[2].dst_options = all_address_options_except_immediate;

    operations[3].name = "sub";
    operations[3].opcode = 3;
    operations[3].src_count = 4;
    operations[3].src_options = all_address_options;
    operations[3].dst_count = 3;
    operations[3].dst_options = all_address_options_except_immediate;

    operations[4].name = "lea";
    operations[4].opcode = 4;
    operations[4].src_count = 2;
    operations[4].src_options = direct_and_mat;
    operations[4].dst_count = 3;
    operations[4].dst_options = all_address_options_except_immediate;

    operations[5].name = "clr";
    operations[5].opcode = 5;
    operations[5].src_count = 0;
    operations[5].src_options = NULL;
    operations[5].dst_count = 3;
    operations[5].dst_options = all_address_options_except_immediate;

    operations[6].name = "not";
    operations[6].opcode = 6;
    operations[6].src_count = 0;
    operations[6].src_options = NULL;
    operations[6].dst_count = 3;
    operations[6].dst_options = all_address_options_except_immediate;

    operations[7].name = "inc";
    operations[7].opcode = 7;
    operations[7].src_count = 0;
    operations[7].src_options = NULL;
    operations[7].dst_count = 3;
    operations[7].dst_options = all_address_options_except_immediate;

    operations[8].name = "dec";
    operations[8].opcode = 8;
    operations[8].src_count = 0;
    operations[8].src_options = NULL;
    operations[8].dst_count = 3;
    operations[8].dst_options = all_address_options_except_immediate;

    operations[9].name = "jmp";
    operations[9].opcode = 9;
    operations[9].src_count = 0;
    operations[9].src_options = NULL;
    operations[9].dst_count = 3;
    operations[9].dst_options = all_address_options_except_immediate;

    operations[10].name = "bne";
    operations[10].opcode = 10;
    operations[10].src_count = 0;
    operations[10].src_options = NULL;
    operations[10].dst_count = 3;
    operations[10].dst_options = all_address_options_except_immediate;

    operations[11].name = "jsr";
    operations[11].opcode = 11;
    operations[11].src_count = 0;
    operations[11].src_options = NULL;
    operations[11].dst_count = 3;
    operations[11].dst_options = all_address_options_except_immediate;

    operations[12].name = "red";
    operations[12].opcode = 12;
    operations[12].src_count = 0;
    operations[12].src_options = NULL;
    operations[12].dst_count = 3;
    operations[12].dst_options = all_address_options_except_immediate;

    operations[13].name = "prn";
    operations[13].opcode = 13;
    operations[13].src_count = 0;
    operations[13].src_options = NULL;
    operations[13].dst_count = 4;
    operations[13].dst_options = all_address_options;

    operations[14].name = "rts";
    operations[14].opcode = 14;
    operations[14].src_count = 0;
    operations[14].src_options = NULL;
    operations[14].dst_count = 0;
    operations[14].dst_options = NULL;

    operations[15].name = "stop";
    operations[15].opcode = 15;
    operations[15].src_count = 0;
    operations[15].src_options = NULL;
    operations[15].dst_count = 0;
    operations[15].dst_options = NULL;

    command_arr = malloc(sizeof(int));
    memory_arr = malloc(sizeof(int));
    if (command_arr == NULL || memory_arr == NULL)
    {
        return memory_file_error(&memory_arr, &symbols, &command_arr, result);
    }

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        Operation* operation = NULL;
        Symbol* symbol = NULL;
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
                return memory_file_error(&memory_arr, &symbols, &command_arr, result);
            }
            strncpy(symbol_name, word, strlen(word) - 1);
            symbol_name[strlen(word) - 1] = '\0';

            word = get_word_and_rest_ptr(&ptr, " \t\n");
            if (word && (strcmp(word, ".entry") == 0 || strcmp(word, ".extern") == 0))
            {
                print_warning("Symbol define before extern/entry", line_number);
                free(symbol_name);
            }
            else if (!is_valid_symbol(symbol_name, saved_words, saved_words_count, &symbols, line_number, macros))
            {
                free(symbol_name);
                found_error = 1;
            }
            else
            {
                symbol = malloc(sizeof(Symbol));
                if (!symbol)
                {
                    free(symbol_name);
                    return memory_file_error(&memory_arr, &symbols, &command_arr, result);
                }

                symbol->name = symbol_name;
                symbol->address = 0; /* delete */
                symbol->type = 0; /* delete */

                if (!insert_node(&symbols, symbol))
                {
                    free_symbol(symbol);
                    return memory_file_error(&memory_arr, &symbols, &command_arr, result);
                }
            }
        }

        if (is_first_word_in(word, data_words, data_words_count))
        {
            if (symbol)
            {
                symbol->address = DC;
                symbol->type = DATA;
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
                    int number;
                    if (!is_valid_number_parse(word, line_number, &number, MAX_DATA_VALUE))
                    {
                        found_error = 1;
                    }
                    else if (!resize_array(&memory_arr, &DC, 1))
                    {
                        return memory_file_error(&memory_arr, &symbols, &command_arr, result);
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
                        return memory_file_error(&memory_arr, &symbols, &command_arr, result);
                    }
                    memory_arr[DC - 1] = (int)*word;
                    word++;
                }

                if (!resize_array(&memory_arr, &DC, 1))
                {
                    return memory_file_error(&memory_arr, &symbols, &command_arr, result);
                }
                memory_arr[DC - 1] = '\0';
            }
            else if (is_first_word_equal(word, ".mat"))
            {
                int rows, cols, size, status;
                char* first_word;
                char* second_word;

                if (!parse_mat_brackets(&ptr, &first_word, &second_word, line_number))
                {
                    found_error = 1;
                    continue;
                }

                rows = parse_number(first_word, &status);
                if (status)
                {
                    print_error("Non-integer data in brackets", line_number);
                    continue;
                }

                cols = parse_number(second_word, &status);
                if (status)
                {
                    print_error("Non-integer data in brackets", line_number);
                    continue;
                }

                size = rows * cols;
                if (!resize_array(&memory_arr, &DC, size))
                {
                    return memory_file_error(&memory_arr, &symbols, &command_arr, result);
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
            if (!is_valid_symbol(word, saved_words, saved_words_count, &symbols, line_number, macros))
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
                return memory_file_error(&memory_arr, &symbols, &command_arr, result);
            }
            strncpy(symbol_name, word, strlen(word));
            symbol_name[strlen(word)] = '\0';

            symbol = malloc(sizeof(Symbol));
            if (!symbol)
            {
                free(symbol_name);
                return memory_file_error(&memory_arr, &symbols, &command_arr, result);
            }

            symbol->name = symbol_name;
            symbol->address = EXTERN_ADDRESS;
            symbol->type = EXTERN;

            if (!insert_node(&symbols, symbol))
            {
                free_symbol(symbol);
                return memory_file_error(&memory_arr, &symbols, &command_arr, result);
            }
        }

        else if ((operation = find_operation(operations, OPERATIONS_COUNT, word)))
        {
            int src_address_option = 0;
            int dst_address_option = 0;
            char* src = NULL;
            char* dst = NULL;
            int size = 0;
            int is_2_reg = 0;
            int command_code = 0;

            if (symbol)
            {
                symbol->address = IC;
                symbol->type = CODE;
            }

            ptr = skip_spaces(ptr);
            if (ptr && (ptr[0] == ',' || double_commas || end_with_comma))
            {
                print_error("Comma misplaced", line_number);
                found_error = 1;
                continue;
            }

            size++; /* cell for instruction coding */

            if (operation->src_count != 0)
            {
                src = get_argument(&ptr);
                src_address_option = get_address_option(src, registers, registers_count);
                size += get_cell_num_by_address_option(src_address_option);
            }

            if (operation->dst_count != 0)
            {
                dst = get_argument(&ptr);
                dst_address_option = get_address_option(dst, registers, registers_count);
                size += get_cell_num_by_address_option(dst_address_option);
            }

            if (dst_address_option == src_address_option && src_address_option == REGISTER)
            {
                is_2_reg = 1;
                size--;
            }

            /* todo make sure src_address_option, dst_address_option are in the options array */

            if (!resize_array(&command_arr, &IC, size))
            {
                return memory_file_error(&memory_arr, &symbols, &command_arr, result);
            }

            /* todo: add ARE */
            command_code = A;
            command_code += (dst_address_option << 2);
            command_code += (src_address_option << 4);
            command_code += (operation->opcode << 6);
            command_arr[IC - size] = command_code;

            if (operation->src_count != 0)
            {
                if (src_address_option == IMMEDIATE)
                {
                    int number;
                    if (!is_valid_number_parse(src+1, line_number, &number, MAX_CODE_VALUE))
                    {
                        found_error = 1;
                        continue;
                    }

                    command_arr[IC - size + 1] = A + (number << 2);
                    size--;
                }
                else if (src_address_option == DIRECT)
                {
                    List empty = {NULL, NULL};
                    if (!is_valid_symbol(src, saved_words, saved_words_count, &empty, line_number, macros))
                    {
                        found_error = 1;
                        continue;
                    }

                    command_arr[IC - size + 1] = 0;
                    size--;
                    /* todo: code address */
                }
                else if (src_address_option == MAT)
                {
                    char* first_word;
                    char* second_word;
                    int status, rows, cols;

                    src = strchr(src, '[');
                    if (!parse_mat_brackets(&src, &first_word, &second_word, line_number))
                    {
                        found_error = 1;
                        continue;
                    }

                    if (!is_first_word_in(first_word, registers, registers_count) || !is_first_word_in(
                        second_word, registers, registers_count))
                    {
                        print_error("Not registers in brackets", line_number);
                        continue;
                    }

                    rows = parse_number(first_word+1, &status);
                    cols = parse_number(second_word+1, &status);
                    command_arr[IC - size + 1] = 0; /* todo: add find mat name and delete */
                    command_arr[IC - size + 2] = A + (rows << 6) + (cols << 2);
                    size -= 2;
                }
                else if (src_address_option == REGISTER)
                {
                    int number, status;
                    number = parse_number(src+1, &status);
                    number <<= 6;
                    command_arr[IC - size + 1] = A + number;
                    size--;
                }
            }

            if (operation->dst_count != 0)
            {
                if (dst_address_option == IMMEDIATE)
                {
                    int number;
                    if (!is_valid_number_parse(dst+1, line_number, &number, MAX_CODE_VALUE))
                    {
                        found_error = 1;
                        continue;
                    }

                    command_arr[IC - size + 1] = A + number << 2;
                }
                else if (dst_address_option == DIRECT)
                {
                    List empty = {NULL, NULL};
                    if (!is_valid_symbol(dst, saved_words, saved_words_count, &empty, line_number, macros))
                    {
                        found_error = 1;
                        continue;
                    }

                    command_arr[IC - size + 1] = 0;
                    /* todo: code address */
                }
                else if (dst_address_option == MAT)
                {
                    char* first_word;
                    char* second_word;
                    int status, rows, cols;

                    dst = strchr(dst, '[');
                    if (!parse_mat_brackets(&dst, &first_word, &second_word, line_number))
                    {
                        found_error = 1;
                        continue;
                    }

                    if (!is_first_word_in(first_word, registers, registers_count) || !is_first_word_in(
                        second_word, registers, registers_count))
                    {
                        print_error("Not registers in brackets", line_number);
                        continue;
                    }

                    rows = parse_number(first_word+1, &status);
                    cols = parse_number(second_word+1, &status);
                    command_arr[IC - size + 1] = 0; /* todo: add find mat name and delete */
                    command_arr[IC - size + 2] = A + (rows << 6) + (cols << 2);
                }
                else if (dst_address_option == REGISTER)
                {
                    int number, status;
                    number = parse_number(dst+1, &status);
                    number <<= 2;
                    if (is_2_reg)
                    {
                        command_arr[IC - size] += number;
                    }
                    else command_arr[IC - size + 1] = A + number;
                }
            }

            word = get_word_and_rest_ptr(&ptr, " \t\n");
            if (word)
            {
                found_error = 1;
                print_error("Extraneous text after end of line", line_number);
                continue;
            }
        }
    }

    do_on_each_data(&symbols, (void (*)(void*))print); /* delete */
    for (line_number = 0; line_number < DC; line_number++)
    {
        printf("%d, ", memory_arr[line_number]);
    }
    printf("\n");
    for (line_number = 0; line_number < IC; line_number++)
    {
        print_first_10_bits_twos_complement(command_arr[line_number]);
    }
    printf("\n");
    printf("%d\n", found_error); /* delete */
    *result = ASSEMBLE_ERROR; /* make it good */
    clean_first_walkthrough_memory(&symbols, command_arr, memory_arr); /* move to after second walkthrough */
    return NULL;
}
