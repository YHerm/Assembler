#ifndef CONSTANTS_H
#define CONSTANTS_H

#define MAX_LINE_LENGTH 81 /* Max processed length for a line */
#define MEMORY_START_ADDRESS 100 /* The first memory writing index */
#define MAX_DATA_VALUE 511 /* Max processed value of data */
#define MAX_CODE_VALUE 127 /* Max processed value of an integer in command */
#define DEFAULT_BASE 10 /* The standard number base, decimal */

/* Numeral representation errors*/
#define MEMORY_OR_FILE_ERROR 2 /* Numeral representation for the occurance of an error in the file or memory*/
#define ASSEMBLE_ERROR 1 /* Numeral representation for the occurance of an error in the process*/
#define GOOD 0 /* Numeral representation symboling no error has occured*/

/* Numeral representation for datas*/
#define A 0 /* Numeral representation for absulute data*/
#define E 1 /* Numeral representation for extern data*/
#define R 2 /* Numeral representation for relocatable data*/

/* Numeral representation for types*/
#define CODE 1 /* Numeral representation for code type*/
#define EXTERN 2 /* Numeral representation for extern type*/
#define DATA 3 /* Numeral representation for data type*/

#endif
