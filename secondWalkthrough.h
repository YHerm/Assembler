
#ifndef ASSEMBLER_SECONDWALKTHROUGH_H
#define ASSEMBLER_SECONDWALKTHROUGH_H


int add_symbols_addresses(Symbol *symbolTable, Node *indexList, int result[]);
int Line_process_entry(char *line, Symbol *symbolTable, int lineNumber);
int walkthrough_stage_two(FILE* file, List* symbolTable, List indexlist, int result[]);

#endif //ASSEMBLER_SECONDWALKTHROUGH_H