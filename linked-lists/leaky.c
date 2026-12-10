/* leaky.c: build a list of three nodes and free only the first one. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct node {
    char word[16];
    struct node *next;
};

static struct node *push(struct node *head, const char *word) {
    struct node *n = malloc(sizeof *n);
    snprintf(n->word, sizeof n->word, "%s", word);
    n->next = head;
    return n;
}

int main(void) {
    struct node *head = NULL;
    head = push(head, "pear");
    head = push(head, "fig");
    head = push(head, "plum");
    for (struct node *p = head; p != NULL; p = p->next) printf("%s ", p->word);
    printf("\n");
    free(head);  /* BUG: the other two nodes are never freed */
    head = NULL;
    return 0;
}
