// main.c: GIVEN code. fscheck [-n] fs.img: check an xv6 file-system image
// and print one line per problem, then a summary line.
//   exit status 0: no problems (orphans and a committed log are not problems:
//                  xv6 finishes them itself at the next boot)
//   exit status 1: problems
//   exit status 2: the image cannot be checked
// -n: do not replay a committed transaction from the log first; check the
// disk exactly as it is.
#include <stdio.h>
#include <string.h>
#include "fscheck.h"

int main(int argc, char *argv[])
{
  int replay = 1;
  if (argc == 3 && strcmp(argv[1], "-n") == 0) {
    replay = 0;
    argv++;
    argc--;
  }
  if (argc != 2) {
    fprintf(stderr, "usage: fscheck [-n] fs.img\n");
    return 2;
  }
  load_image(argv[1]); // exits with status 2 if it cannot

  if (!check_superblock()) {
    printf("%s: cannot check further\n", imgname);
    return 2;
  }
  int n = check_log();
  if (n > 0) {
    note("the log holds a committed transaction of %d block%s; xv6 installs it at the next boot",
         n, n == 1 ? "" : "s");
    if (replay) {
      replay_log();
      note("checking the image as it will be after that replay");
    } else {
      note("-n: checking the disk as it is, without that replay");
    }
  }
  check_inodes();
  check_dirs();
  check_links();
  check_bitmap();

  if (nproblems == 0 && norphans == 0)
    printf("%s: clean\n", imgname);
  else
    printf("%s: %d problem%s, %d orphan%s\n", imgname, nproblems, nproblems == 1 ? "" : "s",
           norphans, norphans == 1 ? "" : "s");
  return nproblems > 0 ? 1 : 0;
}
