#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include "listutil.h"
#include "constants.h"

typedef struct Macro
{
    char* name;
    char* buffer;
} Macro;

Macro* find_macro(List* list, char* word)
{
    Node* ptr = list->head;
    while (ptr != NULL)
    {
        Macro* macro = ptr->data;
        if (is_first_word_equal(macro->name, word))
        {
            return macro;
        }
        ptr = ptr->next;
    }
    return NULL;
}

void skip_line(char buffer[], FILE* file)
{
    while (strchr(buffer, '\n') == NULL && !feof(file))
    {
        memset(buffer, '\0', MAX_LINE_LENGTH);
        fgets(buffer, MAX_LINE_LENGTH, file);
    }
}

int does_line_ended(char buffer[], FILE* file)
{
    return strchr(buffer, '\n') == NULL && !feof(file);
}

void free_macro(Macro* macro)
{
    free(macro->name);
    free(macro->buffer);
    free(macro);
}

void clean_file(char* fullFilename, FILE* file)
{
    fclose(file);
    remove(fullFilename);
}

void clean_pre_assemble_memory(char* fullFilename, List* list)
{
    free(fullFilename);
    do_on_each_data(list, (void (*)(void*))free_macro);
    free_list(list);
}

void error_clean(char* fullFilename, List* list, FILE* file)
{
    clean_file(fullFilename, file);
    clean_pre_assemble_memory(fullFilename, list);
}


FILE* pre_assemble(FILE* file, char* filename, int* result)
{
    char* saved_words[] = {
        "mov", "cmp", "add", "sub", "not", "clr", "lea", "inc", "dec", "jmp", "bne", "red", "prn", "jsr",
        "rts", "stop", "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "PSW", ".data", ".string", ".mat", ".entry", ".extern",
        "data", "string", "mat", "entry", "extern"
    };
    int saved_words_len = sizeof(saved_words) / sizeof(saved_words[0]);
    int found_error = 0;
    int is_reading_macro = 0;
    int line_number = 0;
    char buffer[MAX_LINE_LENGTH] = {0};
    char* ptr;
    List macro_list = {NULL, NULL};
    Macro* current_macro = NULL;
    FILE* pre_assemble_file;
    int name_len = 0;
    int old_len = 0;
    int line_len = 0;
    char* temp;

    char* fullFilename = add_extension(filename, "am");
    if (fullFilename == NULL)
    {
        *result = MEMORY_OR_FILE_ERROR;
        return NULL;
    }
    pre_assemble_file = fopen(fullFilename, "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", fullFilename);
        *result = MEMORY_OR_FILE_ERROR;
        return NULL;
    }

    while (fgets(buffer, MAX_LINE_LENGTH, file) != NULL)
    {
        line_number++;
        ptr = skip_spaces(buffer);

        if (*ptr == ';' || *ptr == '\n' || *ptr == '\0')
        {
        } /* skip line */
        else if (!is_reading_macro && (current_macro = find_macro(&macro_list, buffer)) != NULL)
        {
            ptr = skip_word(ptr);
            if (!is_line_empty(ptr))
            {
                found_error = 1;
                printf("Found error in line %d: Unexpected characters after macro keyword!\n", line_number);
            }
            else
            {
                fputs(current_macro->buffer, pre_assemble_file);
            }
        }
        else if (is_first_word_equal(ptr, "mcro"))
        {
            ptr = skip_word(ptr);
            ptr = skip_spaces(ptr);
            if (is_first_word_in(ptr, saved_words, saved_words_len))
            {
                found_error = 1;
                printf("Found error in line %d: Macro name is illegal!\n", line_number);
            }
            else
            {
                char* word_begin = ptr;
                ptr = skip_word(ptr);
                if (!is_line_empty(ptr))
                {
                    found_error = 1;
                    printf("Found error in line %d: Character appear in the same line as macro declaration!\n", line_number);
                }
                else
                {
                    Macro* new_macro = malloc(sizeof(Macro));
                    if (!new_macro)
                    {
                        printf("Memory allocation failed\n");
                        error_clean(fullFilename, &macro_list, pre_assemble_file);
                        *result = MEMORY_OR_FILE_ERROR;
                        return NULL;
                    }

                    name_len = ptr - word_begin;
                    new_macro->name = malloc(name_len + 1);
                    if (!new_macro->name)
                    {
                        printf("Memory allocation failed for name\n");
                        free(new_macro);
                        error_clean(fullFilename, &macro_list, pre_assemble_file);
                        *result = MEMORY_OR_FILE_ERROR;
                        return NULL;
                    }
                    strncpy(new_macro->name, word_begin, name_len);
                    new_macro->name[name_len] = '\0';

                    new_macro->buffer = malloc(1);
                    if (!new_macro->buffer)
                    {
                        printf("Memory allocation failed for name\n");
                        free(new_macro->name);
                        free(new_macro);
                        error_clean(fullFilename, &macro_list, pre_assemble_file);
                        *result = MEMORY_OR_FILE_ERROR;
                        return NULL;
                    }
                    new_macro->buffer[0] = '\0';

                    current_macro = new_macro;
                    is_reading_macro = 1;
                }
            }
        }
        else if (is_first_word_equal(ptr, "mcroend"))
        {
            ptr = skip_word(ptr);
            if (!is_line_empty(ptr))
            {
                found_error = 1;
                printf("Found error in line %d: Character appear in the same line as macroend!\n", line_number);
            }
            if (current_macro != NULL)
            {
                if (!insert_node(&macro_list, current_macro))
                {
                    error_clean(fullFilename, &macro_list, pre_assemble_file);
                    *result = MEMORY_OR_FILE_ERROR;
                    return NULL;
                }
                current_macro = NULL;
            }
            is_reading_macro = 0;
        }
        else if (is_reading_macro && !found_error)
        {
            old_len = strlen(current_macro->buffer);
            line_len = strlen(buffer);
            temp = realloc(current_macro->buffer, old_len + line_len + 1); /* +1 for '\n' or '\0' */
            if (!temp)
            {
                printf("Memory allocation failed during macro append\n");
                error_clean(fullFilename, &macro_list, pre_assemble_file);
                *result = MEMORY_OR_FILE_ERROR;
                return NULL;
            }
            current_macro->buffer = temp;
            strcat(current_macro->buffer, buffer);
        }
        else if (!found_error)
        {
            fputs(buffer, pre_assemble_file);
        }

        if (does_line_ended(buffer, file))
        {
            found_error = 1;
            printf("Found error in line %d: Line exceeds length limit!\n", line_number);
            skip_line(buffer, file);
        }

        memset(buffer, '\0', MAX_LINE_LENGTH);
    }

    if (current_macro != NULL)
    {
        free_macro(current_macro);
    }

    if (found_error)
    {
        error_clean(fullFilename, &macro_list, pre_assemble_file);
        *result = ASSEMBLE_ERROR;
        return NULL;
    }

    clean_pre_assemble_memory(fullFilename, &macro_list);
    *result = GOOD;
    return pre_assemble_file;
}
