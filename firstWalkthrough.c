#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "constants.h"
#include "errorutil.h"
#include "symbolutil.h"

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

#define MEMORY_SIZE 256
#define MEMORY_START 100

#define DST_FIRST_BIT 2
#define SRC_FIRST_BIT 4
#define OPERATION_FIRST_BIT 6
#define DST_REG_FIRST_BIT 2
#define SRC_REG_FIRST_BIT 6
#define NUM_FIRST_BIT 2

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


int is_valid_number_parse(char* word, int line_number, int* number, int max_value)
{
    int status;
    *number = parse_number(word, &status, DEFAULT_BASE);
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


void clean_first_walkthrough_memory(List* list, int* command_arr, int* memory_arr)
{
    if (command_arr != NULL) free(command_arr);
    if (memory_arr != NULL) free(memory_arr);
    do_on_each_data(list, (void (*)(void*))free_symbol);
    free_list(list);
}

int memory_file_error(int** memory_arr, List* symbols, int** command_arr)
{
    printf("Memory allocation failed\n");
    clean_first_walkthrough_memory(symbols, *command_arr, *memory_arr);
    return MEMORY_OR_FILE_ERROR;
}


void print(Symbol* symbol)
{
    printf("%s, %d, %d\n", symbol->name, symbol->address, symbol->type);
} /* delete */

void add_to_address(Symbol* symbol, int start_address, int icf)
{
    if (symbol->type == DATA)
    {
        symbol->address += icf + start_address;
    }
    else if (symbol->type == CODE)
    {
        symbol->address += start_address;
    }
}

void fix_addresses(List* symbols, int start_address, int icf)
{
    Node* ptr = symbols->head;
    while (ptr)
    {
        add_to_address(ptr->data, start_address, icf);
        ptr = ptr->next;
    }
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


void print_first_10_bits_twos_complement(int value)
{
    unsigned int masked = value & 0x3FF;
    int i;

    for (i = 9; i >= 0; i--)
    {
        unsigned int bit = (masked >> i) & 1;
        printf("%u", bit);
    }
    printf("\n");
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

int handle_immediate(char* operand, int line_number, int* IC, int command_arr[], int* L)
{
    int number;
    if (!is_valid_number_parse(operand + 1, line_number, &number, MAX_CODE_VALUE))
    {
        return ASSEMBLE_ERROR;
    }

    command_arr[*IC - *L + 1] = A + (number << NUM_FIRST_BIT);
    (*L)--;
    return GOOD;
}

int handle_direct(char* operand, int line_number, int* IC, int command_arr[], int* L, char** saved_words,
                  int saved_words_count, List* macros, List* symbol_reminders)
{
    List empty = {NULL, NULL};
    SymbolReminder* symbol_reminder;
    char* symbol_name;

    if (!is_valid_symbol(operand, saved_words, saved_words_count, &empty, line_number, macros))
    {
        return ASSEMBLE_ERROR;
    }

    symbol_reminder = malloc(sizeof(SymbolReminder));
    if (!symbol_reminder)
    {
        return MEMORY_OR_FILE_ERROR;
    }

    symbol_name = malloc(strlen(operand) + 1);
    if (!symbol_name)
    {
        free(symbol_reminder);
        return MEMORY_OR_FILE_ERROR;
    }
    strncpy(symbol_name, operand, strlen(operand));
    symbol_name[strlen(operand)] = '\0';

    symbol_reminder->name = symbol_name;
    symbol_reminder->index = *IC - *L + 1;

    if (!insert_node(symbol_reminders, symbol_reminder))
    {
        free_symbol_reminder(symbol_reminder);
        return MEMORY_OR_FILE_ERROR;
    }

    command_arr[symbol_reminder->index] = 0;
    (*L)--;
    return GOOD;
}

int handle_mat(char* operand, int line_number, int* IC, int command_arr[], int* L, char** registers, int registers_count, List* symbol_reminders)
{
    char* first_word;
    char* second_word;
    int status, rows, cols;
    SymbolReminder* symbol_reminder;
    char* symbol_name;
    char* temp = operand;

    operand = strchr(operand, '[');
    if (!parse_mat_brackets(&operand, &first_word, &second_word, line_number))
    {
        return ASSEMBLE_ERROR;
    }

    if (!is_first_word_in(first_word, registers, registers_count) || !is_first_word_in(
        second_word, registers, registers_count))
    {
        print_error("Not registers in brackets", line_number);
        return ASSEMBLE_ERROR;
    }

    rows = parse_number(first_word + 1, &status, DEFAULT_BASE);
    cols = parse_number(second_word + 1, &status, DEFAULT_BASE);
    command_arr[*IC - *L + 1] = 0; /* todo: add find mat name and delete */
    command_arr[*IC - *L + 2] = A + (rows << SRC_REG_FIRST_BIT) + (cols << DST_REG_FIRST_BIT);
    (*L) -= 2;

    symbol_reminder = malloc(sizeof(SymbolReminder));
    if (!symbol_reminder)
    {
        return MEMORY_OR_FILE_ERROR;
    }

    symbol_name = malloc(temp - operand + 1);
    if (!symbol_name)
    {
        free(symbol_reminder);
        return MEMORY_OR_FILE_ERROR;
    }
    strncpy(symbol_name, temp, temp - operand);
    symbol_name[temp - operand] = '\0';

    symbol_reminder->name = symbol_name;
    symbol_reminder->index = *IC - *L + 1;

    if (!insert_node(symbol_reminders, symbol_reminder))
    {
        free_symbol_reminder(symbol_reminder);
        return MEMORY_OR_FILE_ERROR;
    }

    return GOOD;
}

int handle_register(char* operand, int* IC, int command_arr[], int* L, int is_src, int is_2_reg)
{
    int number, status;
    number = parse_number(operand + 1, &status, DEFAULT_BASE);
    number <<= (is_src ? SRC_REG_FIRST_BIT : DST_REG_FIRST_BIT);
    if (is_2_reg && !is_src)
    {
        command_arr[*IC - *L] += number;
    }
    else command_arr[*IC - *L + 1] = A + number;
    (*L)--;
    return GOOD;
}

int is_valid_address_option(int address_option, int is_src, Operation* operation)
{
    int i;
    int count = is_src ? operation->src_count : operation->dst_count;
    int* options = is_src ? operation->src_options : operation->dst_options;
    for (i = 0; i < count; i++)
    {
        if (address_option == options[i])
        {
            return 1;
        }
    }
    return 0;
}

int process_operand(int address_option, char* operand, int line_number, int* IC, int command_arr[], int* L,
                    char** saved_words,
                    int saved_words_count,
                    List* macros, char** registers, int registers_count, int is_src, int is_2_reg, Operation* operation, List*
                    symbol_reminders)
{
    int result;

    if (!is_valid_address_option(address_option, is_src, operation))
    {
        print_error("Invalid address option", line_number);
        return ASSEMBLE_ERROR;
    }

    switch (address_option)
    {
    case IMMEDIATE: result = handle_immediate(operand, line_number, IC, command_arr, L);
        break;
    case DIRECT: result = handle_direct(operand, line_number, IC, command_arr, L, saved_words, saved_words_count, macros,
                                        symbol_reminders);
        break;
    case MAT: result = handle_mat(operand, line_number, IC, command_arr, L, registers, registers_count, symbol_reminders);
        break;
    case REGISTER: result = handle_register(operand, IC, command_arr, L, is_src, is_2_reg);
        break;
    default: result = 0;
    }
    return result;
}

int walkthrough(FILE* file, List* symbols, List* macros, int* IC, int* command_arr, int* DC, int* memory_arr, char** saved_words,
                int saved_words_count, List* symbol_reminders)
{
    char* data_words[] = {".data", ".string", ".mat"};
    int data_words_count = sizeof(data_words) / sizeof(data_words[0]);

    char* registers[] = {"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7"};
    int registers_count = sizeof(registers) / sizeof(registers[0]);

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
        return memory_file_error(&memory_arr, symbols, &command_arr);
    }

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        Operation* operation = NULL;
        Symbol* symbol = NULL;
        int double_commas, end_with_comma;
        char* ptr = buffer;
        line_number++;

        double_commas = has_2_consecutive_commas(buffer);
        end_with_comma = is_ending_with_comma(buffer);


        word = get_word_and_rest_ptr(&ptr, " \t\n");
        if (is_symbol_definition(word))
        {
            char* symbol_name;
            symbol_name = malloc(strlen(word));
            if (!symbol_name)
            {
                return memory_file_error(&memory_arr, symbols, &command_arr);
            }
            strncpy(symbol_name, word, strlen(word) - 1);
            symbol_name[strlen(word) - 1] = '\0';

            word = get_word_and_rest_ptr(&ptr, " \t\n");
            if (word && (strcmp(word, ".entry") == 0 || strcmp(word, ".extern") == 0))
            {
                print_warning("Symbol define before extern/entry", line_number);
                free(symbol_name);
            }
            else if (!is_valid_symbol(symbol_name, saved_words, saved_words_count, symbols, line_number, macros))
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
                    return memory_file_error(&memory_arr, symbols, &command_arr);
                }

                symbol->name = symbol_name;
                symbol->address = 0; /* delete */
                symbol->type = 0; /* delete */

                if (!insert_node(symbols, symbol))
                {
                    free_symbol(symbol);
                    return memory_file_error(&memory_arr, symbols, &command_arr);
                }
            }
        }

        if (is_first_word_in(word, data_words, data_words_count))
        {
            if (symbol)
            {
                symbol->address = *DC;
                symbol->type = DATA;
            }

            if (is_first_word_equal(word, ".data"))
            {
                int parse_error = 0;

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

                while (!parse_error && word)
                {
                    int number;
                    if (!is_valid_number_parse(word, line_number, &number, MAX_DATA_VALUE))
                    {
                        found_error = 1;
                        parse_error = 1;
                    }
                    else if (!resize_array(&memory_arr, DC, 1))
                    {
                        return memory_file_error(&memory_arr, symbols, &command_arr);
                    }
                    else
                    {
                        memory_arr[*DC - 1] = number;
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
                    if (!resize_array(&memory_arr, DC, 1))
                    {
                        return memory_file_error(&memory_arr, symbols, &command_arr);
                    }
                    memory_arr[*DC - 1] = (int)*word;
                    word++;
                }

                if (!resize_array(&memory_arr, DC, 1))
                {
                    return memory_file_error(&memory_arr, symbols, &command_arr);
                }
                memory_arr[*DC - 1] = '\0';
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

                rows = parse_number(first_word, &status, DEFAULT_BASE);
                if (status)
                {
                    print_error("Non-integer data in brackets", line_number);
                    continue;
                }

                cols = parse_number(second_word, &status, DEFAULT_BASE);
                if (status)
                {
                    print_error("Non-integer data in brackets", line_number);
                    continue;
                }

                size = rows * cols;
                if (!resize_array(&memory_arr, DC, size))
                {
                    return memory_file_error(&memory_arr, symbols, &command_arr);
                }

                if (!parse_mat_data(&ptr, size, memory_arr, DC, line_number))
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
            if (!is_valid_symbol(word, saved_words, saved_words_count, symbols, line_number, macros))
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
                return memory_file_error(&memory_arr, symbols, &command_arr);
            }
            strncpy(symbol_name, word, strlen(word));
            symbol_name[strlen(word)] = '\0';

            symbol = malloc(sizeof(Symbol));
            if (!symbol)
            {
                free(symbol_name);
                return memory_file_error(&memory_arr, symbols, &command_arr);
            }

            symbol->name = symbol_name;
            symbol->address = EXTERN_ADDRESS;
            symbol->type = EXTERN;

            if (!insert_node(symbols, symbol))
            {
                free_symbol(symbol);
                return memory_file_error(&memory_arr, symbols, &command_arr);
            }
        }

        else if ((operation = find_operation(operations, OPERATIONS_COUNT, word)))
        {
            int src_address_option = 0;
            int dst_address_option = 0;
            char* src = NULL;
            char* dst = NULL;
            int L = 0;
            int is_2_reg = 0;
            int command_code = 0;

            if (symbol)
            {
                symbol->address = *IC;
                symbol->type = CODE;
            }

            ptr = skip_spaces(ptr);
            if (ptr && (ptr[0] == ',' || double_commas || end_with_comma))
            {
                print_error("Comma misplaced", line_number);
                found_error = 1;
                continue;
            }

            L++; /* cell for instruction coding */

            if (operation->src_count != 0)
            {
                src = get_argument(&ptr);
                src_address_option = get_address_option(src, registers, registers_count);
                L += get_cell_num_by_address_option(src_address_option);
            }

            if (operation->dst_count != 0)
            {
                dst = get_argument(&ptr);
                dst_address_option = get_address_option(dst, registers, registers_count);
                L += get_cell_num_by_address_option(dst_address_option);
            }

            if (dst_address_option == src_address_option && src_address_option == REGISTER)
            {
                is_2_reg = 1;
                L--;
            }
            if (!resize_array(&command_arr, IC, L))
            {
                return memory_file_error(&memory_arr, symbols, &command_arr);
            }

            command_code = A;
            command_code += (dst_address_option << DST_FIRST_BIT);
            command_code += (src_address_option << SRC_FIRST_BIT);
            command_code += (operation->opcode << OPERATION_FIRST_BIT);
            command_arr[*IC - L] = command_code;

            if (operation->src_count != 0)
            {
                int status = process_operand(src_address_option, src, line_number, IC, command_arr, &L, saved_words,
                                             saved_words_count,
                                             macros, registers, registers_count, 1, is_2_reg, operation, symbol_reminders);
                if (status == MEMORY_OR_FILE_ERROR)
                {
                    return memory_file_error(&memory_arr, symbols, &command_arr); /* TODO ADD symbol reminders */
                }
                if (status == ASSEMBLE_ERROR)
                {
                    found_error = 1;
                    continue;
                }
            }
            if (operation->dst_count != 0)
            {
                int status = process_operand(dst_address_option, dst, line_number, IC, command_arr, &L, saved_words,
                                             saved_words_count,
                                             macros, registers, registers_count, 0, is_2_reg, operation, symbol_reminders);
                if (status == MEMORY_OR_FILE_ERROR)
                {
                    return memory_file_error(&memory_arr, symbols, &command_arr); /* TODO ADD symbol reminders */
                }
                if (status == ASSEMBLE_ERROR)
                {
                    found_error = 1;
                    continue;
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

        else
        {
            print_error("Unknown instruction", line_number);
            found_error = 1;
        }
    }

    if (*DC + *IC + MEMORY_START >= MEMORY_SIZE)
    {
        printf("Error: Memory overflow.\n");
        found_error = 1;
    }

    if (found_error)
    {
        clean_first_walkthrough_memory(symbols, command_arr, memory_arr);
        return ASSEMBLE_ERROR;
    }

    fix_addresses(symbols, MEMORY_START_ADDRESS, *IC);

    do_on_each_data(symbols, (void (*)(void*))print); /* delete */
    printf("Code coding (IC): %d\n", *IC);
    for (line_number = 0; line_number < *IC; line_number++)
    {
        print_first_10_bits_twos_complement(command_arr[line_number]);
    }
    printf("\n");
    printf("Memory coding (DC): %d\n", *DC);
    for (line_number = 0; line_number < *DC; line_number++)
    {
        print_first_10_bits_twos_complement(memory_arr[line_number]);
    }
    printf("\n");

    clean_first_walkthrough_memory(symbols, command_arr, memory_arr); /* move to after second walkthrough */
    return GOOD;
    /* todo: make success and fail consistent */
    /* todo: make lists for gal */
    /* todo: test all cases */
    /* todo: clean */
}
