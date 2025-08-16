#include <stdio.h>

/*
 * Helper to print a message with its type and line number.
 * Prints a formatted message in the style: "<type> in line <line_number>: <msg>."
 * It is intended for internal use by report_error and report_warning.
 *
 * @param type The type of message (e.g., "Error", "Warning").
 * @param msg The message text to print.
 * @param line_number The line number associated with the message.
 */
void report_message(char* type, char* msg, int line_number)
{
    printf("%s in line %d: %s.\n", type, line_number, msg);
}

/*
 * Print an error message with the line number. Uses report_message to format the message as an "Error".
 *
 * @param msg The error message to print.
 * @param line_number The line number where the error occurred.
 */
void report_error(char* msg, int line_number)
{
    report_message("Error", msg, line_number);
}

/*
 * Print a warning message with the line number. Uses report_message to format the message as a "Warning".
 *
 * @param msg The warning message to print.
 * @param line_number The line number where the warning occurred.
 */
void report_warning(char* msg, int line_number)
{
    report_message("Warning", msg, line_number);
}
