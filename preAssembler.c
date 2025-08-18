#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "errorutil.h"
#include "constants.h"
#include "macroutil.h"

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
 * Free memory allocated for the pre assembled filename.
 *
 * @param full_filename  Pointer to filename string.
 */
void clean_pre_assemble_memory(char* full_filename)
{
    free(full_filename);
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
    clean_pre_assemble_memory(full_filename);
}

/*
 * Perform the pre assembly step
 * 	Expands macros
 * 	Checks for line length and syntax errors
 * 	Writes processed lines to a pre assembly file
 *
 * @param file               Pointer to original source file pointer.
 * @param filename           Pointer to base filename.
 * @param result             represents exit state of function.
 * @param macros             Pointer to list of macros.
 * @param saved_words        Array of reserved word.
 * @param saved_words_count  Couner for reserved words.
 * @return File pointer to pre-assembled file on success or NULL on error.
 */
FILE* pre_assemble(FILE* file, char* filename, int* result, List* macros, char** saved_words, int saved_words_count)
{
    int found_error = 0; /* Whether there are errors in current line */
    int is_reading_macro = 0; /* Whether currently reading a macro body */
    int line_number = 0; /* Current line number in base file */
    char buffer[MAX_LINE_LENGTH] = {0}; /* Current line buffer */
    char* ptr; /* Pointer to change line buffer */
    Macro* current_macro = NULL; /* Pointer to the current macro */
    FILE* pre_assemble_file; /* Output the pre assembled file */
    int name_len = 0; /* Length of macro name */
    int old_len = 0; /* Previous length of macro content */
    int line_len = 0; /* Length of current line buffer */
    char* temp;  /* Temporary pointer */

	/* Allocate pre assembled filename */
    char* full_filename = add_extension(filename, "am");
    if (full_filename == NULL)
    {
        *result = MEMORY_OR_FILE_ERROR;
        return NULL;
    }

    /* Open pre assembled file */
    pre_assemble_file = fopen(full_filename, "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", full_filename);
        *result = MEMORY_OR_FILE_ERROR;
        return NULL;
    }

	/* Process each line in the base file */
    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        line_number++;
        ptr = skip_spaces(buffer); /* Skip leading spaces */

		/* Skip comments or empty lines */
        if (*ptr == ';' || *ptr == '\n' || *ptr == '\0')
        {
        } /* skip line */

		/* Expand existing macro if found */
        else if (!is_reading_macro && (current_macro = find_macro(macros, buffer)) != NULL)
        {
            ptr = skip_word(ptr);
            if (!is_line_empty(ptr))
            {
                found_error = 1;
                report_error("Unexpected characters after macro keyword", line_number);
            }
            else
            {
                fputs(current_macro->content, pre_assemble_file);
            }
        }
		/* Define a new macro */
        else if (is_first_word_equal(ptr, "mcro"))
        {
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
			/* Validate macro name */
            if (is_first_word_in(ptr, saved_words, saved_words_count))
            {
                found_error = 1;
                report_error("Macro name is illegal", line_number);
            }
            else
            {
                char* word_begin = ptr;
                ptr = skip_word(ptr);
                if (!is_line_empty(ptr))
                {
                    found_error = 1;
                    report_error("Character appear in the same line as macro declaration", line_number);
                }
                else
                {
					/* Allocate new macro */
                    Macro* new_macro = malloc(sizeof(Macro));
                    if (!new_macro)
                    {
                        printf("Memory allocation failed\n");
                        error_clean(full_filename, pre_assemble_file);
                        *result = MEMORY_OR_FILE_ERROR;
                        return NULL;
                    }

                    name_len = ptr - word_begin;
                    new_macro->name = malloc(name_len + 1);
                    if (!new_macro->name)
                    {
                        printf("Memory allocation failed for name\n");
                        free(new_macro);
                        error_clean(full_filename, pre_assemble_file);
                        *result = MEMORY_OR_FILE_ERROR;
                        return NULL;
                    }
                    strncpy(new_macro->name, word_begin, name_len);
                    new_macro->name[name_len] = '\0';

                    new_macro->content = malloc(1);
                    if (!new_macro->content)
                    {
                        printf("Memory allocation failed for name\n");
                        free(new_macro->name);
                        free(new_macro);
                        error_clean(full_filename, pre_assemble_file);
                        *result = MEMORY_OR_FILE_ERROR;
                        return NULL;
                    }
                    new_macro->content[0] = '\0';

                    current_macro = new_macro;
                    is_reading_macro = 1;
                }
            }
        } /* End of macro definition */
        else if (is_first_word_equal(ptr, "mcroend"))
        {
            ptr = skip_word(ptr);
            if (!is_line_empty(ptr))
            {
                found_error = 1;
                report_error("Character appear in the same line as macroend", line_number);
            }
            if (current_macro != NULL)
            {
                if (!append_node(macros, current_macro))
                {
                    error_clean(full_filename, pre_assemble_file);
                    *result = MEMORY_OR_FILE_ERROR;
                    return NULL;
                }
                current_macro = NULL;
            }
            is_reading_macro = 0;
        }
		/* Insert line to current macro content */
        else if (is_reading_macro && !found_error)
        {
            old_len = strlen(current_macro->content);
            line_len = strlen(buffer);
            temp = realloc(current_macro->content, old_len + line_len + 1); /* +1 for '\n' or '\0' */
            if (!temp)
            {
                printf("Memory allocation failed during macro append\n");
                error_clean(full_filename, pre_assemble_file);
                *result = MEMORY_OR_FILE_ERROR;
                return NULL;
            }
            current_macro->content = temp;
            strcat(current_macro->content, buffer);
        }
		/* Write line to pre assembled file if no error */
        else if (!found_error)
        {
            fputs(buffer, pre_assemble_file);
        }

		/* Check if line length exceeding buffer */
        if (does_line_ended(buffer, file))
        {
            found_error = 1;
            report_error("Line exceeds length limit", line_number);
            skip_line(buffer, file);
        }

        memset(buffer, '\0', MAX_LINE_LENGTH);
    }

	 /* Free macro being read if file ended unexpectedly */
    if (current_macro != NULL)
    {
        free_macro(current_macro);
    }

    if (found_error)
    {
        error_clean(full_filename, pre_assemble_file);
        *result = ASSEMBLE_ERROR;
        return NULL;
    }

    clean_pre_assemble_memory(full_filename);
    *result = GOOD;
    return pre_assemble_file;
}
