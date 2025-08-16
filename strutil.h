#ifndef STRUTIL_H
#define STRUTIL_H

char* add_extension(char* filename, char* extension);
char* skip_spaces(char* str);
char* skip_word(char* str);
int is_first_word_equal(char* str1, char* str2);
int is_line_empty(char *line);
int is_first_word_in(char* word, char* words[], int len);
int has_2_consecutive_commas(const char* line);
char* trim_whitespace(char* line);
int is_ending_with_comma(char* line);
char* get_word_and_rest_ptr(char** line, char chars_to_skip[]);
char* get_argument(char** ptr);
int parse_number(const char* text, int* status, int base);
char* trim(char* str);
#endif
