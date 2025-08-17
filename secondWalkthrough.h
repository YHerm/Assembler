
#ifndef ASSEMBLER_SECONDWALKTHROUGH_H
#define ASSEMBLER_SECONDWALKTHROUGH_H


int add_symbols_adresses(Symbol *symbolTable, Node *indexList, int result[]);
int Line_procces_entry(char *line, Symbol *symbolTable, int lineNumber);
int Walkthrough_stage_two(FILE* file, List* symbolTable, List indexlist, int result[]) {

#endif //ASSEMBLER_SECONDWALKTHROUGH_H