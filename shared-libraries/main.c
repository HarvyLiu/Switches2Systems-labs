/* main.c: the program you link three ways (given). It exits with the
   library's count, so echo $? shows 2. */
#include "greet.h"

int main(void) {
    greet("world");
    greet("again");
    return greet_count;
}
