
#ifndef ASSEMBLER_SECONDWALKTHROUGH_H
#define ASSEMBLER_SECONDWALKTHROUGH_H


int add_symbols_addresses(Symbol *symbols, Node *symbol_reminders, int result[]);
int Line_process_entry(char *line, Symbol *symbols, int lineNumber);
int walkthrough_stage_two(FILE* file, List* symbols, List symbol_reminders, int result[]);

#endif //ASSEMBLER_SECONDWALKTHROUGH_H