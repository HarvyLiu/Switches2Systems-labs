/* whereis.c: where is libgreet in this process's memory?
   It calls greet, then prints the lines of its own /proc/self/maps that
   name libgreet.so.1. */
#include <stdio.h>
#include <string.h>
#include "greet.h"

int main(void) {
    greet("whereis");
    /* TODO (checkpoint 4): open /proc/self/maps for reading, read it line by
       line with fgets into a char array of 512 bytes, and print each line
       that contains "libgreet.so.1" (strstr). Close the file and return 0.
       If it does not open, return 1. */
    return 0;
}
