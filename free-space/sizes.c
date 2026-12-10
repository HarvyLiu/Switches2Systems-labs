/* sizes.c: OSTEP's two structs (Chapter 17) on this computer, next to this
 * lab's. OSTEP's node_t and header_t hold an int; this lab's hold a
 * size_t. */
#include <stdalign.h>
#include <stddef.h>
#include <stdio.h>

#include "flist.h"

typedef struct ostep_node {     /* OSTEP's node_t */
    int size;
    struct ostep_node *next;
} ostep_node;

typedef struct {                /* OSTEP's header_t */
    int size;
    int magic;
} ostep_header;

int main(void) {
    printf("OSTEP's node_t:   sizeof %zu, next at offset %zu\n", sizeof(ostep_node), offsetof(ostep_node, next));
    printf("OSTEP's header_t: sizeof %zu\n", sizeof(ostep_header));
    printf("4096 - sizeof(node_t) = %zu\n", 4096 - sizeof(ostep_node));
    printf("this lab's node_t %zu, header_t %zu\n", sizeof(node_t), sizeof(header_t));
    printf("alignof(max_align_t) = %zu\n", alignof(max_align_t));
    return 0;
}
