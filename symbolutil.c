#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbolutil.h"
#include "listutil.h"
#include "errorutil.h"
#include "strutil.h"
#include "constants.h"
#include "macroutil.h"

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
        report_error("Symbol exceed length limit", line);
        return 0;
    }
    if (!isalpha(symbol_name[0]))
    {
        report_error("Symbol must start with a letter", line);
        return 0;
    }
    if (is_first_word_in(symbol_name, saved_words, saved_words_len))
    {
        report_error("Symbol is a reserved word", line);
        return 0;
    }
    if (find_symbol(symbols, symbol_name))
    {
        report_error("Symbol already defined", line);
        return 0;
    }
    if (find_macro(macros, symbol_name))
    {
        report_error("Symbol already defined as macro", line);
        return 0;
    }
    while (symbol_name[count])
    {
        if (!isalnum(symbol_name[count]))
        {
            report_error("Symbol contains invalid character", line);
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

void free_symbol_reminder(SymbolReminder* symbol_reminder) {
	free(symbol_reminder->name);
    free(symbol_reminder);
}