#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "words.h"

struct node *list_push(struct node *head, const char *word) {
    struct node *n = malloc(sizeof *n);
    if (n == NULL) return head;
    snprintf(n->word, sizeof n->word, "%s", word);
    n->next = head;
    return n;
}

struct node *list_append(struct node *head, const char *word) {
    /* TODO: make a node like list_push does, with next set to NULL.
     * If head is NULL, the new node is the whole list. Otherwise walk to
     * the last node (the one whose next is NULL) and link the new node
     * after it. */
    (void)word;
    return head;
}

size_t list_length(const struct node *head) {
    /* TODO: walk the list and count the nodes. */
    (void)head;
    return 0;
}

void list_free(struct node *head) {
    /* TODO: free every node. Save head->next in a variable BEFORE you
     * call free(head): after the free, the node is no longer yours. */
    (void)head;
}

struct tree *tree_insert(struct tree *t, const char *word) {
    /* TODO: if t is NULL, make a node (left and right NULL) and return it.
     * Otherwise insert into t->left when strcmp(word, t->word) < 0, and
     * into t->right when not, and return t. Recursion does the walking. */
    (void)word;
    return t;
}

void tree_free(struct tree *t) {
    /* TODO: free both children first, then the node itself. */
    (void)t;
}

/* Appends the tree's words in order. pos is how much of out is used. */
static size_t join_from(const struct tree *t, char *out, size_t size, size_t pos) {
    if (t == NULL) return pos;
    pos = join_from(t->left, out, size, pos);
    pos += (size_t)snprintf(out + pos, size - pos, "%s%s", pos > 0 ? " " : "", t->word);
    return join_from(t->right, out, size, pos);
}

void tree_join(const struct tree *t, char *out, size_t size) {
    out[0] = '\0';
    join_from(t, out, size, 0);
}
