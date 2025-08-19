#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "errorutil.h"
#include "constants.h"
#include "macroutil.h"

#define MACRO_DEFINE "mcro"
#define MACRO_DEFINE_END "mcroend"

/*
 * Skip the rest of the current line in a file if it exceeds the buffer size.
 *
 * @param buffer  Current line buffer.
 * @param file    Pointer to the file.
 */
void skip_line(char buffer[], FILE* file)
{
    /* Continue reading lines until newline is found or the file has ended */
    while (strchr(buffer, '\n') == NULL && !feof(file))
    {
        memset(buffer, '\0', MAX_LINE_LENGTH);
        fgets(buffer, MAX_LINE_LENGTH, file);
    }
}

/*
 * Check whether the current line has ended.
 *
 * @param buffer  Current line buffer.
 * @param file    Pointer to the file.
 * @return 1 if the line has not ended, 0 if newline found or file ends reached.
 */
int does_line_ended(char buffer[], FILE* file)
{
    return strchr(buffer, '\n') == NULL && !feof(file);
}

/*
 * Close a file and remove it from the filesystem.
 *
 * @param full_filename  Pointer to filename to remove.
 * @param file          File pointer to close.
 */
void clean_file_memory(char* full_filename, FILE* file)
{
    fclose(file);
    remove(full_filename);
}

/*
 * Perform full cleanup after an error during pre-assembly:
 * closes the file and frees allocated memory.
 *
 * @param full_filename  Pointer of filename to clean up.
 * @param file          Pointer of file to close.
 */
void error_clean(char* full_filename, FILE* file)
{
    clean_file_memory(full_filename, file);
    free(full_filename);
}

/*
 * Handle memory or file allocation error during pre-assembly.
 * Cleans up resources and sets result to MEMORY_OR_FILE_ERROR.
 *
 * @param full_filename  Pointer to filename.
 * @param file           File pointer to close.
 * @param result         Pointer to result variable to update.
 * @return NULL.
 */
FILE* memory_file_error(char* full_filename, FILE* file, int* result)
{
    error_clean(full_filename, file);
    *result = MEMORY_OR_FILE_ERROR;
    return NULL;
}

/*
 * Write the content of a macro into a file if no syntax error is found.
 *
 * @param macro       Pointer to the macro.
 * @param file        Output file pointer.
 * @param line        Current line content.
 * @param line_number Current line number in source file.
 * @return ASSEMBLE on error or GOOD on success.
 */
int write_macro_content(Macro* macro, FILE* file, char* line, int line_number)
{
    if (!is_line_empty(line))
    {
        report_error("Unexpected characters after macro keyword", line_number);
        return ASSEMBLE_ERROR;
    }

    fputs(macro->content, file);
    return GOOD;
}

/*
 * Check if the given line is a macro definition.
 *
 * @param line  Current line string.
 * @return Binary flag whether the line is a macro definition.
 */
int is_macro_definition(char* line)
{
    return is_first_word_equal(line, MACRO_DEFINE);
}

/*
 * Check if the given line is a macro definition end.
 *
 * @param line  Current line string.
 * @return Binary flag whether the line starts with a macro definition ending.
 */
int is_macro_definition_end(char* line)
{
    return is_first_word_equal(line, MACRO_DEFINE_END);
}

/*
 * Define a new macro from a given line, validating its name and allocating memory.
 *
 * @param line              Current line string starting from macro name.
 * @param saved_words       Array of reserved words.
 * @param saved_words_count Number of reserved words.
 * @param status            Output status code.
 * @param line_number       Current line number in source file.
 * @return Newly allocated macro pointer on success or NULL on error.
 */
Macro* define_macro(char* line, char** saved_words, int saved_words_count, int* status, int line_number)
{
    char* word_begin = line; /* Pointer to beginning of macro name */
    Macro* macro; /* Pointer to macro */

    /* Validate macro name */
    if (is_first_word_in(line, saved_words, saved_words_count))
    {
        report_error("Macro name is a reserved word", line_number);
        *status = ASSEMBLE_ERROR;
        return NULL;
    }

    line = skip_word(line);

    if (!is_line_empty(line))
    {
        report_error("Character appear in the same line as macro declaration", line_number);
        *status = ASSEMBLE_ERROR;
        return NULL;
    }

   /* Allocate macro structure with the given name */
    macro = allocate_macro(word_begin, line - word_begin);
    if (!macro)
    {
        *status = MEMORY_OR_FILE_ERROR;
        return NULL;
    }

    return macro;
}

/*
 * Check if a line is a comment line.
 *
 * @param line  Current line string.
 * @returnFlag base on if the line starts with ';'.
 */
int is_comment_line(char* line)
{
    return *skip_spaces(line) == ';';
}

/*
 * Perform the pre-assembled step
 * 	Expands macros
 * 	Checks for line length and syntax errors
 * 	Writes processed lines to a pre-assembled file
 *
 * @param file               Pointer to original source file pointer.
 * @param filename           Pointer to base filename.
 * @param result             represents exit state of function.
 * @param macros             Pointer to list of macros.
 * @param saved_words        Array of reserved word.
 * @param saved_words_count  Counter for reserved words.
 * @return File pointer to pre-assembled file on success or NULL on error.
 */
FILE* pre_assemble(FILE* file, char* filename, int* result, List* macros, char** saved_words, int saved_words_count)
{
    int found_error = GOOD; /* Whether there are errors in the file */
    int is_reading_macro = 0; /* Whether currently reading a macro body */
    int line_number = 0; /* Current line number in base file */
    char buffer[MAX_LINE_LENGTH] = {0}; /* Current line buffer */
    Macro* current_macro = NULL; /* Pointer to the current macro */
    FILE* pre_assemble_file; /* Output the pre-assembled file */

    /* Allocate pre-assembled filename */
    char* full_filename = add_extension(filename, "am"); /* Represents the full filename (name + extension) */
    if (full_filename == NULL)
    {
        *result = MEMORY_OR_FILE_ERROR;
        return NULL;
    }

    /* Open pre-assembled file */
    pre_assemble_file = fopen(full_filename, "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", full_filename);
        free(full_filename);
        *result = MEMORY_OR_FILE_ERROR;
        return NULL;
    }

    /* Process each line in the base file */
    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        char* ptr = skip_spaces(buffer); /* Pointer to go through line buffer */
        line_number++;

        /* Skip comments or empty lines */
        if (is_comment_line(ptr) || is_line_empty(ptr))
        {
        }

        /* Write to file existing macro content */
        else if (!is_reading_macro && ((current_macro = find_macro(macros, buffer))))
        {
            ptr = skip_word(ptr);
            found_error = write_macro_content(current_macro, pre_assemble_file, ptr, line_number);
        }

        /* Define a new macro */
        else if (is_macro_definition(ptr))
        {
            int status; /* exit status of 'define_macro' function */
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);

            current_macro = define_macro(ptr, saved_words, saved_words_count, &status, line_number);
            if (status == MEMORY_OR_FILE_ERROR)
            {
                return memory_file_error(full_filename, pre_assemble_file, result);
            }
            if (status == ASSEMBLE_ERROR) found_error = ASSEMBLE_ERROR;
            else is_reading_macro = 1;
        }

        /* Finish reading macro */
        else if (is_macro_definition_end(ptr))
        {
            ptr = skip_word(ptr);
            if (!is_line_empty(ptr))
            {
                found_error = ASSEMBLE_ERROR;
                report_error("Character appear in the same line as macroend", line_number);
            }
            if (current_macro && !append_node(macros, current_macro))
            {
                return memory_file_error(full_filename, pre_assemble_file, result);
            }
            current_macro = NULL;
            is_reading_macro = 0;
        }

        /* Insert new line to current macro content */
        else if (is_reading_macro && found_error == GOOD)
        {
            if (add_content(current_macro, buffer) == MEMORY_OR_FILE_ERROR)
            {
                return memory_file_error(full_filename, pre_assemble_file, result);
            }
        }

        /* Write line to pre-assembled file if no error */
        else if (found_error == GOOD)
        {
            fputs(buffer, pre_assemble_file);
        }

        /* Check if line length exceeding buffer and get to its end */
        if (does_line_ended(buffer, file))
        {
            found_error = ASSEMBLE_ERROR;
            report_error("Line exceeds length limit", line_number);
            skip_line(buffer, file);
        }

        memset(buffer, '\0', MAX_LINE_LENGTH);
    }

    if (current_macro != NULL)
    {
        free_macro(current_macro);
    }

    if (found_error == ASSEMBLE_ERROR)
    {
        error_clean(full_filename, pre_assemble_file);
        *result = ASSEMBLE_ERROR;
        return NULL;
    }

    free(full_filename);
    *result = GOOD;
    return pre_assemble_file;
}
