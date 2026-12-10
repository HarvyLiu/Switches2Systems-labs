/* waiter.c: calls greet, then waits 30 seconds, so you can look at its
   memory from another command (given). */
#include <stdio.h>
#include <unistd.h>
#include "greet.h"

int main(void) {
    greet("waiter");
    fflush(stdout);
    sleep(30);
    return 0;
}
