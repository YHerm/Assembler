#ifndef STRUTIL_H
#define STRUTIL_H

/*
 * Create a new string with an extension added. Example: "file" + "txt" -> "file.txt"
 *
 * @param filename Input filename (without extension).
 * @param extension Extension to add (without dot).
 * @return Newly allocated string containing "filename.extension". Caller must free() the returned string.
 */
char* add_extension(char* filename, char* extension);

/*
 * Skip leading spaces (but not newline).
 *
 * @param str Input string.
 * @return Pointer to the first non-space (or '\0').
 */
char* skip_spaces(char* str);

/*
 * Skip over the first word in the string. A "word" is considered a sequence of non-whitespace characters.
 *
 * @param str Input string.
 * @return Pointer to the character after the word.
 */
char* skip_word(char* str);

/*
 * Trim leading and trailing whitespace. Modifies the input string in place by inserting '\0'.
 *
 * @param line Input string to trim.
 * @return Pointer to the trimmed string.
 */
char* trim_whitespace(char* line);

/*
 * Compare if the first word of two strings are equal. Words are compared until whitespace or end of string.
 *
 * @param str1 First string.
 * @param str2 Second string.
 * @return 1 if first words are equal, 0 otherwise.
 */
int is_first_word_equal(char* str1, char* str2);

/*
 * Returns if the first string starts with the second string.
 *
 * @param str1 First string.
 * @param str2 Second string.
 * @return 1 if first word starts with the second, 0 otherwise.
 */
int is_first_word_start_with(char* str1, char* str2);

/*
 * Check if the first word matches any in a list.
 *
 * @param word String to check.
 * @param words Array of words to compare against.
 * @param words_count Number of words in 'words'.
 * @return 1 if first word of 'word' matches one in the list, 0 otherwise.
 */
int is_first_word_in(char* word, char* words[], int words_count);

/*
 * Check if a line is empty (spaces or newline only).
 *
 * @param line Input string.
 * @return 1 if line is empty, 0 otherwise.
 */
int is_line_empty(char* line);

/*
 * Check if the line contains two consecutive commas, ignoring spaces.
 *
 * @param line Input string.
 * @return 1 if found, 0 otherwise.
 */
int has_2_consecutive_commas(const char* line);

/*
 * Check if a line ends with a comma.
 *
 * @param line Input string.
 * @return 1 if last non-space character is ',', 0 otherwise.
 */
int is_ending_with_comma(char* line);

/*
 * Extract next word from a string, splitting by given characters. Modifies the input string in place (replaces delimiter with '\0').
 *
 * @param line Pointer to string pointer. Will be updated to next position.
 * @param chars_to_skip Null-terminated set of delimiter characters.
 * @return Pointer to the extracted word, or NULL if none found.
 */
char* get_word_and_rest_ptr(char** line, char chars_to_skip[]);

/*
 * Get the next argument from a comma-separated line. Trims whitespace around the argument. Modifies input string in place.
 *
 * @param ptr Pointer to line pointer. Will be updated after extraction.
 * @return Pointer to the extracted argument, or NULL if none left.
 */
char* get_argument(char** ptr);

/*
 * Parse an integer from a string with given base. Example: parse_number("1010", &status, 2).
 *
 * @param text String to parse.
 * @param status Output: 0 if parsing succeeded, 1 if failed.
 * @param base Number base (e.g., 10 for decimal, 16 for hex).
 * @return Parsed integer value, or 0 if invalid.
 */
int parse_number(const char* text, int* status, int base);

#endif
