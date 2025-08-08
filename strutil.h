#ifndef STRUTIL_H
#define STRUTIL_H

char* add_extension(char* filename, char* extension);
char* skip_spaces(char* str);
char* skip_word(char* str);
int is_first_word_equal(char* str1, char* str2);
int is_line_empty(char *line);
int is_first_word_in(char* word, char* words[], int len);

#endif
