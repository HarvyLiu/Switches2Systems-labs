// lazydemo: watch xv6 fill lazy pages. Course demo program.
// It grows its memory with sbrk() (eager) and sbrklazy() (lazy), then
// touches the lazy pages in five ways. Once kernel/syscall.h has
// SYS_lazystat, it also prints its lazystat() counts after each step.

#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/syscall.h"
#include "user/user.h"

#define PG 4096

#ifdef SYS_lazystat
static void
show(char *when)
{
  int c[2] = {-1, -1};
  if (lazystat(c) < 0) {
    printf("  [%s: lazystat() failed]\n", when);
    return;
  }
  printf("  [%s: %d filled by usertrap, %d filled by copyin/copyout]\n", when,
         c[0], c[1]);
}
#else
#define show(when)
#endif

int
main(void)
{
  char *e = sbrk(PG);
  e[0] = 'y';
  printf("sbrk: 1 page at %p, store reads back %c\n", e, e[0]);
  show("after sbrk");

  char *p = sbrklazy(6 * PG);
  printf("sbrklazy: 6 pages at %p\n", p);
  show("after sbrklazy");

  printf("load from page 0 reads %d\n", p[0]);
  show("after the load");

  p[PG] = 'x';
  printf("store to page 1, reads back %c\n", p[PG]);
  show("after the store");

  int fd = open("README", O_RDONLY);
  int n = read(fd, p + 3 * PG - 100, 200); // the end of page 2, the start of page 3
  close(fd);
  printf("read() into pages 2-3 returned %d\n", n);
  show("after read()");

  int st;
  if (fork() == 0) {
    void (*f)(void) = (void (*)(void))(p + 4 * PG);
    f();
    exit(0);
  }
  wait(&st);
  printf("jump into page 4: child exit status %d\n", st);

  if (fork() == 0) {
    p[6 * PG] = 1;
    exit(0);
  }
  wait(&st);
  printf("store just past sz: child exit status %d\n", st);
  exit(0);
}
