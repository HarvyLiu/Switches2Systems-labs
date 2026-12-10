/* rand.h: snake-project's tiny pseudo-random generator (rand.c), unchanged.
 * course_srand(seed) sets where the sequence starts; each course_rand()
 * gives the next number, 0 to 65535. Seed 1 gives 15496 24200 33046 46195. */
#ifndef RAND_H
#define RAND_H

void course_srand(unsigned seed);
unsigned course_rand(void);

#endif
