
#ifndef ASSEMBLER_SECONDWALKTHROUGH_H
#define ASSEMBLER_SECONDWALKTHROUGH_H


int add_symbols_addresses(Symbol *symbols, Node *symbol_reminders, int result[]);
int line_process_entry(char *line, Symbol *symbols, int line_number);
int walkthrough_stage_two(FILE* file, List* symbols, List symbol_reminders, int result[]);

#endif