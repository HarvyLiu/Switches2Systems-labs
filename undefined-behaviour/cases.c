/* cases.c: five functions, each with one bug. Fix them one at a time.
 * Run `make reports` to see what the sanitizers say about each. */
#include <stdlib.h>
#include "cases.h"

/* Case 1 */
int sum_of_squares(int n) {
    int *sq = malloc(n * sizeof *sq);
    int total = 0;

    for (int i = 0; i <= n; i++) {
        sq[i] = (i + 1) * (i + 1);
    }
    for (int i = 0; i < n; i++) {
        total += sq[i];
    }
    free(sq);
    return total;
}

/* Case 2 */
int first_score(void) {
    int *scores = malloc(4 * sizeof *scores);

    scores[0] = 93;
    scores[1] = 71;
    free(scores);
    return scores[0];
}

/* Case 3 */
int middle(int low, int high) {
    return (low + high) / 2;
}

/* Case 4 */
char grade_for(int score) {
    static const char table[] = {'F', 'F', 'F', 'F', 'F', 'F', 'D', 'C', 'B', 'A'};
    char letter = table[score / 10];

    return letter;
}

/* Case 5 */
unsigned low_bits(int n) {
    return (1u << n) - 1u;
}
