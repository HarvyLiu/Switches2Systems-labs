/* test_words: checks the list and tree functions. Prints one line per test;
 * exits 1 if any fails. Built with the sanitizers, so a leak, a read of
 * freed memory or a double free stops the run with a report. */
#include <stdio.h>
#include <string.h>
#include "words.h"

static int failures = 0;

static void check(const char *name, int ok, const char *why) {
    if (ok) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s: %s\n", name, why);
        failures++;
    }
}

static void check_length(const char *name, const struct node *head, size_t want) {
    char why[64];
    size_t got = list_length(head);
    snprintf(why, sizeof why, "got %zu, want %zu", got, want);
    check(name, got == want, why);
}

/* The words of a list, joined with single spaces. */
static void join_list(const struct node *head, char *out, size_t size) {
    out[0] = '\0';
    for (const struct node *p = head; p != NULL; p = p->next) {
        size_t used = strlen(out);
        snprintf(out + used, size - used, "%s%s", used > 0 ? " " : "", p->word);
    }
}

int main(void) {
    char text[128];

    /* Print each line at once: when the leak checker ends the run, text
     * still waiting in the output buffer would be lost. */
    setbuf(stdout, NULL);

    check_length("list_length(empty list)", NULL, 0);

    struct node *list = NULL;
    list = list_push(list, "pear");
    list = list_push(list, "fig");
    list = list_push(list, "plum");
    check_length("list_length(three words)", list, 3);
    join_list(list, text, sizeof text);
    check("list_push puts words on the front", strcmp(text, "plum fig pear") == 0, text);
    list_free(list);

    struct node *queue = NULL;
    queue = list_append(queue, "pear");
    queue = list_append(queue, "fig");
    queue = list_append(queue, "plum");
    join_list(queue, text, sizeof text);
    check("list_append keeps the order", strcmp(text, "pear fig plum") == 0, text);
    list_free(queue);

    struct tree *tree = NULL;
    const char *words[] = {"pear", "fig", "plum", "apple", "kiwi"};
    for (int i = 0; i < 5; i++) tree = tree_insert(tree, words[i]);
    tree_join(tree, text, sizeof text);
    check("tree_insert keeps the words in sorted order", strcmp(text, "apple fig kiwi pear plum") == 0, text);
    check("pear is the root, the first word inserted",
          tree != NULL && strcmp(tree->word, "pear") == 0, "the root is not pear");
    tree_free(tree);

    if (failures == 0) printf("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
