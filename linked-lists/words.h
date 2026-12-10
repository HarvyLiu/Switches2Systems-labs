/* words.h: a list and a sorted tree of words for the linked-lists lab. */
#ifndef WORDS_H
#define WORDS_H

#include <stddef.h>

/* A list node. word is a copy of the text, so the node owns it. */
struct node {
    char word[16];
    struct node *next;
};

/* A tree node: words smaller than this one go left, the others go right. */
struct tree {
    char word[16];
    struct tree *left;
    struct tree *right;
};

/* Make a new node holding a copy of word, put it on the FRONT of the list
 * and return the new head. (Written for you.) */
struct node *list_push(struct node *head, const char *word);

/* Make a new node and put it at the END of the list. Return the head: the
 * new node if the list was empty, otherwise the head you were given. */
struct node *list_append(struct node *head, const char *word);

/* The number of nodes in the list. NULL is the empty list: 0. */
size_t list_length(const struct node *head);

/* Free every node of the list. NULL is fine: do nothing. */
void list_free(struct node *head);

/* Insert a copy of word into the sorted tree t and return the root: a new
 * node if t is NULL, otherwise t. A word that is smaller (by strcmp) than
 * a node's word goes left. Others, equal words included, go right. */
struct tree *tree_insert(struct tree *t, const char *word);

/* Free every node of the tree. NULL is fine: do nothing. */
void tree_free(struct tree *t);

/* Write the words of the tree in sorted order, separated by single spaces,
 * into out (size bytes, always ending with '\0'). (Written for you.) */
void tree_join(const struct tree *t, char *out, size_t size);

#endif
