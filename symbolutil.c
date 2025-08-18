#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbolutil.h"
#include "listutil.h"
#include "errorutil.h"
#include "strutil.h"
#include "macroutil.h"

/*
 * Find a symbol in the list whose name matches the first word of the text.
 * Iterates through the list of macros and compares each symbol's name
 * to the first word of the given text.
 *
 * @param symbols List of symbols.
 * @param text Input text to check (first word is compared).
 * @return Pointer to the Symbol if found, NULL otherwise.
 */
Symbol* find_symbol(List* symbols, char* text)
{
    Node* ptr = symbols->head; /* Current node in the iteration */
    while (ptr)
    {
        Symbol* symbol = ptr->data; /* Current symbol in the iteration */
        if (is_first_word_equal(symbol->name, text)) return symbol;
        ptr = ptr->next;
    }
    return NULL;
}

/*
 * Checks if a word is a symbol definition. A symbol definition is identified if it ends with a ':'.
 *
 * @param word Word to check.
 * @return 1 if it's a definition, 0 otherwise.
 */
int is_symbol_definition(const char* word)
{
    return word && word[strlen(word) - 1] == ':';
}

/*
 * Validates whether a symbol name is legal and unique.
 * Checks length, starting character, reserved words, duplicates
 * (in both symbols and macros), and allowed characters (letters and digits).
 *
 * @param symbol_name The proposed symbol name.
 * @param saved_words Array of reserved words.
 * @param saved_words_len Number of reserved words.
 * @param symbols List of existing symbols.
 * @param line Line number (for error reporting).
 * @param macros List of defined macros.
 * @return 1 if valid, 0 if invalid.
 */
int is_valid_symbol(char* symbol_name, char* saved_words[], int saved_words_len, List* symbols, int line, List* macros)
{
    int count = 0; /* Counter of the symbol name length */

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

/*
 * Frees memory allocated for the symbol's name, and the symbol structure itself.
 *
 * @param symbol Pointer to the Symbol to free.
 */
void free_symbol(Symbol* symbol)
{
    free(symbol->name);
    free(symbol);
}

/*
 * Frees memory allocated for the symbol reminder's name, and the symbol reminder structure itself.
 *
 * @param symbol_reminder Pointer to the SymbolReminder to free.
 */
void free_symbol_reminder(SymbolReminder* symbol_reminder)
{
    free(symbol_reminder->name);
    free(symbol_reminder);
}
