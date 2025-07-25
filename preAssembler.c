#include <stdio.h>

FILE* pre_assemble(FILE* file, char filename[])
{
    FILE* pre_assemble_file = fopen("assemble.am", "w+");
    if (pre_assemble_file == NULL)
    {
        printf("Error creating file %s\n", fullFilename);
    }


    // read line
    // is macro
    // is new macro

    return pre_assemble_file;
}

int main()
{
    printf("Hello World!\n");
}
