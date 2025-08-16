#ifndef ERRORUTIL_H
#define ERRORUTIL_H

/* Prints the given message in an error format, including the line number. */
void report_error(char* msg, int line_number);

/* Prints the given message in a warning format, including the line number. */
void report_warning(char* msg, int line_number);

#endif
