#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "createfiles.h"
#include "symbolutil.h"


static bool list_to_file(symbol *symb, char *originName, char *extension) {
    FILE *file_desc;

    char *filename = strallocat(filename, file_extension);
    file_desc = fopen(filename, "w");


    if (file_desc == NULL) {
        printf("Unable to create or rewrite to file %s.", originName);
        return false;
    }
    if (symb == NULL) return true;



    fprintf(file_desc, "%s %.7ld", symb->next, symb->address);
    while ((symb = symb->next) != NULL) {
        fprintf(file_desc, "\n%s %.7ld", symb->next, symb->address);
    }


    fclose(file_desc);
    return true;
}