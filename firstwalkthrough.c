#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "constants.h"
#include "errorutil.h"
#include "symbolutil.h"

#define DATA_WORD ".data" /* Saved word for data define line */
#define STRING_WORD ".string" /* Saved word for string define line */
#define MAT_WORD ".mat" /* Saved word for mat define line */
#define ENTRY_WORD ".entry" /* Saved word for entry define line */
#define EXTERN_WORD ".extern" /* Saved word for external symbol define line */

#define EXTERN_ADDRESS 0   /* Default address placeholder for external symbols */

#define IMMEDIATE 0        /* Addressing mode: immediate (#number) */
#define DIRECT 1           /* Addressing mode: direct (symbol) */
#define MAT 2              /* Addressing mode: matrix (symbol[row][col]) */
#define REGISTER 3         /* Addressing mode: register (r0..r7) */

#define MEMORY_SIZE 256    /* Total available memory words */
#define MEMORY_START 100   /* First memory cell available for code/data */

#define DST_FIRST_BIT 2    /* Bit offset for destination operand encoding */
#define SRC_FIRST_BIT 4    /* Bit offset for source operand encoding */
#define OPERATION_FIRST_BIT 6 /* Bit offset for opcode encoding */
#define DST_REG_FIRST_BIT 2   /* Bit offset for destination register */
#define SRC_REG_FIRST_BIT 6   /* Bit offset for source register */
#define NUM_FIRST_BIT 2       /* Bit offset for immediate number encoding */

#define OPERATIONS_COUNT 16   /* Total number of supported operations */

/* Represents an operation in assembly */
typedef struct Operation
{
    char* name; /* Operation name */
    int opcode; /* Opcode number for encoding */
    int src_count; /* Number of valid source addressing modes */
    int* src_options; /* Array of valid source addressing modes */
    int dst_count; /* Number of valid destination addressing modes */
    int* dst_options; /* Array of valid destination addressing modes */
} Operation;

/*
 * Find an operation definition in the operations table by name.
 *
 * @param operations        Array of Operation structs.
 * @param operations_count  Number of defined operations.
 * @param word              Instruction name to look for.
 * @return Pointer to the Operation struct if found or NULL otherwise.
 */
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
 * Parse and validate an integer from a string ensuring it does not exceed limits.
 *
 * @param word       String containing the number.
 * @param line_number Current line number (for error reporting).
 * @param number     Output parameter for parsed number.
 * @param max_value  Maximum allowed absolute value.
 * @return Binary representation if valid or not.
 */
int is_valid_number_parse(char* word, int line_number, int* number, int max_value)
{
    int status; /* exit status of the 'parse_number' function */
    *number = parse_number(word, &status, DEFAULT_BASE);
    if (status)
    {
        report_error("Non-integer data", line_number);
        return 0;
    }
    if (*number > max_value || *number < -max_value - 1)
    {
        report_error("Integer exceed limits", line_number);
        return 0;
    }
    return 1;
}

/*
 * Reallocate an integer array to a larger size.
 *
 * @param arr     Pointer to integer array to resize.
 * @param length  Pointer to current length (updated on success).
 * @param add     Number of new elements to add.
 * @return 1 on success 0 on allocation failure.
 */
int resize_array(int** arr, int* length, int add)
{
    int* temp = realloc(*arr, (*length + add) * sizeof(int)); /* Creates temporary pointer */
    if (temp == NULL)
    {
        return 0;
    }
    *arr = temp;
    (*length) += add;
    return 1;
}

/*
 * Adjust symbol addresses depending on type.
 *
 * @param symbol        Symbol to update.
 * @param start_address Base starting address.
 * @param icf           Instruction counter final value.
 */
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

/*
 * Fix all symbol addresses in a list by adding the proper offsets.
 *
 * @param symbols       List of symbols.
 * @param start_address Base start address.
 * @param icf           Instruction counter final value.
 */
void fix_addresses(List* symbols, int start_address, int icf)
{
    Node* ptr = symbols->head; /* Pointer to go through the symbol list */
    while (ptr)
    {
        add_to_address(ptr->data, start_address, icf);
        ptr = ptr->next;
    }
}

/*
 * Parse matrix operand with brackets label[row][col].
 *
 * @param ptr          Pointer to line being parsed.
 * @param first_word   Output for first bracket word.
 * @param second_word  Output for second bracket word.
 * @param line_number  Current line number.
 * @return 1 on success, 0 on error.
 */
int parse_mat_brackets(char** ptr, char** first_word, char** second_word, int line_number)
{
    char* word; /* Current used word */
    *ptr = skip_spaces(*ptr);

    if (**ptr != '[' || *(*ptr + 1) == ']' || *(*ptr + 1) == '[')
    {
        report_error("Misplaced bracket", line_number);
        return 0;
    }

    word = get_word_and_rest_ptr(ptr, "[");
    word = trim_whitespace(word);

    if (word[strlen(word) - 1] != ']')
    {
        report_error("Missing bracket", line_number);
        return 0;
    }
    word[strlen(word) - 1] = '\0';
    word = trim_whitespace(word);

    *first_word = word;

    word = get_word_and_rest_ptr(ptr, " \t\n");
    *ptr = skip_spaces(*ptr);
    if (word[strlen(word) - 1] != ']' && **ptr != ']')
    {
        report_error("Missing bracket", line_number);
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

/*
 * Parse numeric data for a mat declaration into memory array.
 *
 * @param ptr        Pointer to current line position.
 * @param size       Expected size of matrix.
 * @param memory_arr Memory array to populate.
 * @param DC         Data counter.
 * @param line_number Current line number.
 * @return 1 on success, 0 on error.
 */
int parse_mat_data(char** ptr, int size, int* memory_arr, int* DC, int line_number)
{
    int i;
    char* arg; /* will contain the argument to enter to the mat */

    *ptr = skip_spaces(*ptr);
    if (has_2_consecutive_commas(*ptr) || is_ending_with_comma(*ptr) || **ptr == ',')
    {
        report_error("Comma misplaced", line_number);
        return 0;
    }

    arg = get_argument(ptr);
    for (i = 0; i < size && arg; i++)
    {
        int number;
        if (!is_valid_number_parse(arg, line_number, &number, MAX_DATA_VALUE))
        {
            return 0;
        }
        memory_arr[*DC - size + i] = number;
        arg = get_argument(ptr);
    }

    for (; i < size; i++) memory_arr[*DC - size + i] = 0;

    return 1;
}

/*
 * Determine addressing mode of an operand.
 *
 * @param word            Operand string.
 * @param registers       Array of register names.
 * @param registers_count Number of registers.
 * @return Addressing option code.
 */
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

/*
 * Get number of memory cells required by addressing mode.
 *
 * @param address_option Addressing mode.
 * @return Number of memory cells.
 */
int get_cell_num_by_address_option(int address_option)
{
    return address_option == MAT ? 2 : 1;
}

/*
 * Handle an immediate addressing operand (e.g., #5).
 * Validates the number and stores it in the command array.
 *
 * @param operand The operand string.
 * @param line_number Line number in source for error reporting.
 * @param IC Instruction counter.
 * @param command_arr Array of encoded commands.
 * @param L Remaining length counter.
 * @return GOOD on success, ASSEMBLE_ERROR on invalid number.
 */
int handle_immediate(char* operand, int line_number, int* IC, int command_arr[], int* L)
{
    int number; /* parsed number */
    if (!is_valid_number_parse(operand + 1, line_number, &number, MAX_CODE_VALUE))
    {
        return ASSEMBLE_ERROR;
    }

    command_arr[*IC - *L + 1] = A + (number << NUM_FIRST_BIT);
    (*L)--;
    return GOOD;
}

/*
 * Handle a direct addressing operand (symbol).
 * Validates symbol, saves a reminder for later resolution,
 * and reserves space in the command array.
 *
 * @param operand The operand string (symbol).
 * @param line_number Line number in source.
 * @param IC Instruction counter.
 * @param command_arr of Array encoded commands.
 * @param L Remaining length counter.
 * @param saved_words List of reserved words.
 * @param saved_words_count Number of reserved words.
 * @param macros List of macros.
 * @param symbol_reminders List of symbol reminders to update later.
 * @return GOOD on success, error code on failure.
 */
int handle_direct(char* operand, int line_number, int* IC, int command_arr[], int* L, char** saved_words,
                  int saved_words_count, List* macros, List* symbol_reminders)
{
    List empty = {NULL, NULL}; /* empty list to not check if equal to existing symbols */
    SymbolReminder* symbol_reminder; /* will contain the new symbol reminder if there are no syntax errors */
    char* symbol_name; /* will contain the new symbol reminder name */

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
    symbol_reminder->line_number = line_number;

    if (!append_node(symbol_reminders, symbol_reminder))
    {
        free_symbol_reminder(symbol_reminder);
        return MEMORY_OR_FILE_ERROR;
    }

    command_arr[symbol_reminder->index] = 0;
    (*L)--;
    return GOOD;
}

/*
 * Handle a matrix operand (symbol[row][col]).
 * Extracts the symbol name, parses the row/col registers,
 * and stores encoded values in the command array.
 *
 * @param operand The operand string.
 * @param line_number Line number in source.
 * @param IC Instruction counter.
 * @param command_arr Array of encoded commands.
 * @param L Remaining length counter.
 * @param registers Array of valid register names.
 * @param registers_count Number of registers.
 * @param symbol_reminders List of symbol reminders.
 * @return GOOD on success, error code on failure.
 */
int handle_mat(char* operand, int line_number, int* IC, int command_arr[], int* L, char** registers, int registers_count,
               List* symbol_reminders)
{
    char* first_word; /* first value in brackets (rows) */
    char* second_word; /* second value in brackets (columns) */
    int status; /* exit code of parse functions */
    int rows_reg_index, cols_reg_index; /* rows_reg_index - rows register index, cols_reg_index - columns register index */
    SymbolReminder* symbol_reminder; /* will contain the new symbol reminder if there are no syntax errors */
    char* symbol_name; /* will contain the new symbol reminder name */

    char* temp = operand; /* pointer to the mat symbol beginning */
    operand = strchr(operand, '[');

    symbol_name = malloc(operand - temp + 1);
    if (!symbol_name)
    {
        return MEMORY_OR_FILE_ERROR;
    }
    strncpy(symbol_name, temp, operand - temp);
    symbol_name[operand - temp] = '\0';

    if (!parse_mat_brackets(&operand, &first_word, &second_word, line_number))
    {
        free(symbol_name);
        return ASSEMBLE_ERROR;
    }

    if (!is_first_word_in(first_word, registers, registers_count) || !is_first_word_in(
        second_word, registers, registers_count))
    {
        free(symbol_name);
        report_error("Not registers in brackets", line_number);
        return ASSEMBLE_ERROR;
    }

    rows_reg_index = parse_number(first_word + 1, &status, DEFAULT_BASE);
    cols_reg_index = parse_number(second_word + 1, &status, DEFAULT_BASE);
    command_arr[*IC - *L + 1] = 0;
    command_arr[*IC - *L + 2] = A + (rows_reg_index << SRC_REG_FIRST_BIT) + (cols_reg_index << DST_REG_FIRST_BIT);

    symbol_reminder = malloc(sizeof(SymbolReminder));
    if (!symbol_reminder)
    {
        free(symbol_name);
        return MEMORY_OR_FILE_ERROR;
    }

    symbol_reminder->name = symbol_name;
    symbol_reminder->index = *IC - *L + 1;
    symbol_reminder->line_number = line_number;

    if (!append_node(symbol_reminders, symbol_reminder))
    {
        free_symbol_reminder(symbol_reminder);
        return MEMORY_OR_FILE_ERROR;
    }

    (*L) -= 2;
    return GOOD;
}

/*
 * Handle a register operand (e.g., r3).
 * Encodes register number into the command array.
 *
 * @param operand The operand string.
 * @param IC Instruction counter.
 * @param command_arr Array of encoded commands.
 * @param L Remaining length counter.
 * @param is_src 1 if source operand, 0 if destination.
 * @param is_2_reg 1 if both operands are registers in same word.
 * @return GOOD on success.
 */
int handle_register(char* operand, int* IC, int command_arr[], int* L, int is_src, int is_2_reg)
{
    int register_index; /* the register index */
    int status; /* exit code of parse functions */
    register_index = parse_number(operand + 1, &status, DEFAULT_BASE);
    register_index <<= (is_src ? SRC_REG_FIRST_BIT : DST_REG_FIRST_BIT);
    if (is_2_reg && !is_src)
    {
        command_arr[*IC - *L] += register_index;
    }
    else command_arr[*IC - *L + 1] = A + register_index;
    (*L)--;
    return GOOD;
}

/*
 * Check if an addressing option is valid for an operation.
 *
 * @param address_option Addressing mode (IMMEDIATE, DIRECT, etc.).
 * @param is_src 1 if source operand, 0 if destination.
 * @param operation The operation definition.
 * @return 1 if valid, 0 otherwise.
 */
int is_valid_address_option(int address_option, int is_src, Operation* operation)
{
    int i;
    int count = is_src ? operation->src_count : operation->dst_count; /* number of address options of src/dst operand */
    int* options = is_src ? operation->src_options : operation->dst_options; /* address options of src/dst operand */
    for (i = 0; i < count; i++)
    {
        if (address_option == options[i])
        {
            return 1;
        }
    }
    return 0;
}

/*
 * Process a single operand according to its addressing mode.
 * Calls the appropriate handler (immediate, direct, mat, register).
 *
 * @param address_option The addressing mode.
 * @param operand Operand string.
 * @param line_number Line number in source.
 * @param IC Instruction counter.
 * @param command_arr Array of encoded commands.
 * @param L Remaining length counter.
 * @param saved_words Reserved words array.
 * @param saved_words_count Number of reserved words.
 * @param macros Macro list.
 * @param registers Register names.
 * @param registers_count Number of registers.
 * @param is_src 1 if source operand, 0 if destination.
 * @param is_2_reg 1 if both operands are registers.
 * @param operation Operation definition.
 * @param symbol_reminders List of symbol reminders.
 * @return GOOD on success, error code on failure.
 */
int process_operand(int address_option, char* operand, int line_number, int* IC, int command_arr[], int* L,
                    char** saved_words,
                    int saved_words_count,
                    List* macros, char** registers, int registers_count, int is_src, int is_2_reg, Operation* operation, List*
                    symbol_reminders)
{
    int result; /* exit result of handle operand functions */

    if (!is_valid_address_option(address_option, is_src, operation))
    {
        report_error("Invalid address option", line_number);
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

/*
 * Perform the first walkthrough of the source file.
 * Parses each line, validates syntax, processes directives (.data, .string, .mat,
 * .extern, .entry), and encodes instructions into memory.
 * Builds the symbol and macro tables, updates IC (instruction counter)
 * and DC (data counter), and records symbol references for later resolution.
 *
 * @param file Input file containing assembly source.
 * @param symbols List of symbols (symbol table) to populate.
 * @param macros List of macros to validate against.
 * @param IC Pointer to instruction counter (updated as instructions are added).
 * @param command_arr Pointer to array of encoded commands (allocated/expanded).
 * @param DC Pointer to data counter (updated as data is added).
 * @param memory_arr Pointer to array holding data segment (allocated/expanded).
 * @param saved_words Array of reserved words (keywords, directives, registers).
 * @param saved_words_count Number of reserved words in saved_words.
 * @param symbol_reminders List of symbol references to resolve later.
 *
 * @return GOOD on success, ASSEMBLE_ERROR if errors were found,
 *         MEMORY_OR_FILE_ERROR on allocation or file read failure.
 */
int walkthrough(FILE* file, List* symbols, List* macros, int* IC, int** command_arr, int* DC, int** memory_arr,
                char** saved_words,
                int saved_words_count, List* symbol_reminders)
{
    char* data_words[] = {DATA_WORD, STRING_WORD, MAT_WORD}; /* all words that represent data coding */
    int data_words_count = sizeof(data_words) / sizeof(data_words[0]); /* number of data words */

    char* registers[] = {"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7"}; /* All available registers names */
    int registers_count = sizeof(registers) / sizeof(registers[0]); /* Number of available registers */

    int line_number = 0; /* Track line numbers for error reporting */
    char buffer[MAX_LINE_LENGTH] = {0}; /* Holds current line from file */
    char* word = NULL; /* Char pointer that helps to parse the line */

    int found_error = 0; /* Error flag for this walkthrough */

    /* Possible and common addressing modes */
    int all_address_options[4] = {IMMEDIATE, DIRECT, MAT, REGISTER};
    int all_address_options_except_immediate[3] = {DIRECT, MAT, REGISTER};
    int direct_and_mat[2] = {DIRECT, MAT};

    Operation operations[OPERATIONS_COUNT]; /* Array of supported operations (opcode + valid addressing modes) */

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

    (*command_arr) = malloc(sizeof(int));
    (*memory_arr) = malloc(sizeof(int));
    if ((*command_arr) == NULL || (*memory_arr) == NULL)
    {
        return MEMORY_OR_FILE_ERROR;
    }

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        Operation* operation = NULL; /* Pointer to recognized operation */
        Symbol* symbol = NULL; /* Symbol being defined on this line */
        int double_commas; /* double_commas - Is there 2 commas next to each-other */
        int end_with_comma; /* end_with_comma - Does line end with comma */
        char* ptr = buffer; /* Parsing pointer within the line */
        line_number++;

        double_commas = has_2_consecutive_commas(buffer);
        end_with_comma = is_ending_with_comma(buffer);

        word = get_word_and_rest_ptr(&ptr, " \t\n");

        /* Handle symbol definition (label:) */
        if (is_symbol_definition(word))
        {
            /* Allocate symbol name (strip trailing ':') */
            char* symbol_name; /* Represents current parsed symbol name */
            symbol_name = malloc(strlen(word));
            if (!symbol_name)
            {
                return MEMORY_OR_FILE_ERROR;
            }
            strncpy(symbol_name, word, strlen(word) - 1);
            symbol_name[strlen(word) - 1] = '\0';

            /* Next word after symbol */
            word = get_word_and_rest_ptr(&ptr, " \t\n");

            /* Invalid if symbol is placed before .extern/.entry */
            if (word && (strcmp(word, ENTRY_WORD) == 0 || strcmp(word, EXTERN_WORD) == 0))
            {
                report_warning("Symbol define before extern/entry", line_number);
                free(symbol_name);
            }
            /* Validate symbol against reserved words/macros */
            else if (!is_valid_symbol(symbol_name, saved_words, saved_words_count, symbols, line_number, macros))
            {
                free(symbol_name);
                found_error = 1;
            }
            else
            {
                /* Create and add symbol to the symbol table */
                symbol = malloc(sizeof(Symbol));
                if (!symbol)
                {
                    free(symbol_name);
                    return MEMORY_OR_FILE_ERROR;
                }

                symbol->name = symbol_name;
                symbol->address = 0;
                symbol->type = 0;
                symbol->is_entry = 0;

                if (!append_node(symbols, symbol))
                {
                    free_symbol(symbol);
                    return MEMORY_OR_FILE_ERROR;
                }
            }
        }

        /* Handle data directives (.data, .string, .mat) */
        if (is_first_word_in(word, data_words, data_words_count) || is_first_word_start_with(word, MAT_WORD))
        {
            if (symbol)
            {
                /* Symbols before data point to current DC */
                symbol->address = *DC;
                symbol->type = DATA;
            }

            if (is_first_word_equal(word, DATA_WORD))
            {
                /* .data directive: parse comma-separated integers */
                int parse_error = 0; /* represent if parse error occurred */

                ptr = skip_spaces(ptr);
                if (double_commas || end_with_comma || ptr[0] == ',')
                {
                    report_error("Comma misplaced", line_number);
                    found_error = 1;
                    continue;
                }

                word = get_argument(&ptr);
                if (!word)
                {
                    report_error("Data with no args", line_number);
                    found_error = 1;
                    continue;
                }

                while (!parse_error && word)
                {
                    int number; /* current parsed number */
                    if (!is_valid_number_parse(word, line_number, &number, MAX_DATA_VALUE))
                    {
                        found_error = 1;
                        parse_error = 1;
                    }
                    else if (!resize_array(memory_arr, DC, 1))
                    {
                        return MEMORY_OR_FILE_ERROR;
                    }
                    else
                    {
                        (*memory_arr)[*DC - 1] = number;
                    }
                    word = get_argument(&ptr);
                }
            }
            else if (is_first_word_equal(word, STRING_WORD))
            {
                /* .string directive: store ASCII chars + null terminator */
                ptr = trim_whitespace(ptr);
                if (!word || ptr[0] != '\"' || ptr[strlen(ptr) - 1] != '\"')
                {
                    report_error("String must start and end with: \" ", line_number);
                    found_error = 1;
                    continue;
                }

                ptr++;
                ptr[strlen(ptr) - 1] = '\0';

                while (*ptr && isprint(*ptr))
                {
                    if (!resize_array(memory_arr, DC, 1))
                    {
                        return MEMORY_OR_FILE_ERROR;
                    }
                    (*memory_arr)[*DC - 1] = (int)*ptr;
                    ptr++;
                }

                if (*ptr)
                {
                    report_error("Inserted a non print character", line_number);
                    found_error = 1;
                    continue;
                }

                if (!resize_array(memory_arr, DC, 1))
                {
                    return MEMORY_OR_FILE_ERROR;
                }
                (*memory_arr)[*DC - 1] = '\0';
            }
            else if (is_first_word_start_with(word, MAT_WORD))
            {
                /* .mat directive: allocate rows*cols elements and store values */
                int rows, cols, size; /* Contains number of rows, columns and total size of the mat */
                int status; /* Exit status of parse operations */
                char* first_word; /* First word written in mat brackets (rows bracket) */
                char* second_word; /* Second word written in mat brackets (columns bracket) */

                /* Get ptr back to be before mat brackets */
                if (strchr(word, '['))
                {
                    *(ptr - 1) = ' ';
                    ptr = word;
                    ptr += strlen(MAT_WORD);
                }

                if (!parse_mat_brackets(&ptr, &first_word, &second_word, line_number))
                {
                    found_error = 1;
                    continue;
                }

                rows = parse_number(first_word, &status, DEFAULT_BASE);
                if (status)
                {
                    report_error("Non-integer data in brackets", line_number);
                    continue;
                }

                cols = parse_number(second_word, &status, DEFAULT_BASE);
                if (status)
                {
                    report_error("Non-integer data in brackets", line_number);
                    continue;
                }

                size = rows * cols;
                if (!resize_array(memory_arr, DC, size))
                {
                    return MEMORY_OR_FILE_ERROR;
                }

                if (!parse_mat_data(&ptr, size, (*memory_arr), DC, line_number))
                {
                    found_error = 1;
                    continue;
                }
            }
        }

        /* Handle .extern directive */
        else if (is_first_word_equal(word, EXTERN_WORD))
        {
            char* symbol_name; /* The name of the external symbol */
            word = get_word_and_rest_ptr(&ptr, " \t\n");
            if (!is_valid_symbol(word, saved_words, saved_words_count, symbols, line_number, macros))
            {
                found_error = 1;
                continue;
            }
            if (*skip_spaces(ptr) != '\0' && *skip_spaces(ptr) != '\n')
            {
                found_error = 1;
                report_error("Extraneous text after end of line", line_number);
                continue;
            }

            symbol_name = malloc(strlen(word) + 1);
            if (!symbol_name)
            {
                return MEMORY_OR_FILE_ERROR;
            }
            strncpy(symbol_name, word, strlen(word));
            symbol_name[strlen(word)] = '\0';

            symbol = malloc(sizeof(Symbol));
            if (!symbol)
            {
                free(symbol_name);
                return MEMORY_OR_FILE_ERROR;
            }

            symbol->name = symbol_name;
            symbol->address = EXTERN_ADDRESS;
            symbol->type = EXTERN;
            symbol->is_entry = 0;

            if (!append_node(symbols, symbol))
            {
                free_symbol(symbol);
                return MEMORY_OR_FILE_ERROR;
            }
        }

        /* Skip entries */
        else if (is_first_word_equal(word, ENTRY_WORD))
        {
            continue;
        }

        /* Handle instructions (mov, cmp, add, etc.) */
        else if ((operation = find_operation(operations, OPERATIONS_COUNT, word)))
        {
            /*
             * Parse operands, validate addressing modes, encode instruction,
             * and update command array.
             */

            int src_address_option = 0; /* Address option of source operand in line */
            int dst_address_option = 0; /* Address option of destination operand in line */
            char* src = NULL; /* Source operand */
            char* dst = NULL; /* Destination operand */
            int L = 0; /* Number of cells to add to the command array */
            int is_2_reg = 0; /* Is 2 operands are registers */
            int command_code = 0; /* Will contain the command line coding */

            if (symbol)
            {
                symbol->address = *IC;
                symbol->type = CODE;
            }

            ptr = skip_spaces(ptr);
            if (ptr && (ptr[0] == ',' || double_commas || end_with_comma))
            {
                report_error("Comma misplaced", line_number);
                found_error = 1;
                continue;
            }

            L++; /* cell for instruction coding */

            /* Diagnose the address options and size of the operands in the line */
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
            if (!resize_array(command_arr, IC, L))
            {
                return MEMORY_OR_FILE_ERROR;
            }

            /* Code the command line */
            command_code = A;
            command_code += (dst_address_option << DST_FIRST_BIT);
            command_code += (src_address_option << SRC_FIRST_BIT);
            command_code += (operation->opcode << OPERATION_FIRST_BIT);
            (*command_arr)[*IC - L] = command_code;

            /* Code the operands into the array */
            if (operation->src_count != 0)
            {
                int status = process_operand(src_address_option, src, line_number, IC, (*command_arr), &L, saved_words,
                                             saved_words_count,
                                             macros, registers, registers_count, 1, is_2_reg, operation, symbol_reminders);
                if (status == MEMORY_OR_FILE_ERROR)
                {
                    return MEMORY_OR_FILE_ERROR;
                }
                if (status == ASSEMBLE_ERROR)
                {
                    found_error = 1;
                    continue;
                }
            }
            if (operation->dst_count != 0)
            {
                int status = process_operand(dst_address_option, dst, line_number, IC, (*command_arr), &L, saved_words,
                                             saved_words_count,
                                             macros, registers, registers_count, 0, is_2_reg, operation, symbol_reminders);
                if (status == MEMORY_OR_FILE_ERROR)
                {
                    return MEMORY_OR_FILE_ERROR;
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
                report_error("Extraneous text after end of line", line_number);
                continue;
            }
        }

        else
        {
            report_error("Unknown instruction", line_number);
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
        return ASSEMBLE_ERROR;
    }

    /* Fix symbol addresses now that IC is known */
    fix_addresses(symbols, MEMORY_START_ADDRESS, *IC);

    return GOOD;
}
