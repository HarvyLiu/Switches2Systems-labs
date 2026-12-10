/* brighten: print the picture, brightened by 64 (0x40). */
#include "picture.h"

int main(void) {
  brighten(house, 64);
  print_hex(house);
  return 0;
}
