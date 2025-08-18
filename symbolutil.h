#ifndef SYMBOLUTIL_H
#define SYMBOLUTIL_H

#include "symbolutil.h"
#include "listutil.h"

#define MAX_SYMBOL_LENGTH 30 /* Maximum length of a symbol name */
#define CODE 1 /* Code symbol type */
#define EXTERN 2 /* Extern symbol type */
#define DATA 3 /* Data symbol type */

/* Represents a symbol in assembly. */
typedef struct Symbol
{
    char* name; /* Symbol name */
    int address; /* Address of the symbol in code */
    int type; /* Symbol type (CODE, DATA, EXTERN) */
    int is_entry; /* Is symbol defined as entry */
} Symbol;

/*
 * Represents a reference to a symbol in assembly code. Used to keep track of symbol usages before resolution.
 */
typedef struct SymbolReminder
{
    char* name; /* Symbol name */
    int index; /* Index of the symbol in the command array */
	int line_number; /* The line of the symbol occurance */
} SymbolReminder;

/*
 * Find a symbol in the list whose name matches the first word of the text.
 *
 * @param symbols List of symbols.
 * @param text Symbol name to search for.
 * @return Pointer to the Symbol if found, NULL otherwise.
 */
Symbol* find_symbol(List* symbols, char* text);

/*
 * Check if a word is a symbol definition (ends with ':').
 *
 * @param word The word to check.
 * @return 1 if it is a symbol definition, 0 otherwise.
 */
int is_symbol_definition(const char* word);

/*
 * Validate a symbol name against assembler rules.
 *
 * @param symbol_name The symbol name to validate.
 * @param saved_words Array of reserved words.
 * @param saved_words_len Number of reserved words.
 * @param symbols List of existing symbols.
 * @param line Line number (for error reporting).
 * @param macros List of defined macros.
 * @return 1 if valid, 0 otherwise.
 */
int is_valid_symbol(char* symbol_name, char* saved_words[], int saved_words_len, List* symbols, int line, List* macros);

/*
 * Free memory allocated for a symbol.
 *
 * @param symbol Pointer to the symbol to free.
 */
void free_symbol(Symbol* symbol);

/*
 * Free memory allocated for a symbol reminder.
 *
 * @param symbol_reminder Pointer to the symbol reminder to free.
 */
void free_symbol_reminder(SymbolReminder* symbol_reminder);


#endif
