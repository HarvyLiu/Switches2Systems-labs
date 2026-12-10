// Course test program (lab drivers): interrupts by PLIC source, counted by
// the kernel and read with intrcount(), around a disk read and a console
// write.
//
//   intrstat    reads README, then writes one line of 64 bytes with one
//               write(), and prints how many UART and virtio disk
//               interrupts each took, then the totals since boot (and
//               the counter for source number 0, which is no device).
#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/memlayout.h"
#include "user/user.h"

int
main(void)
{
  char buf[512], line[64];
  int fd, n, total = 0;

  // the disk: read README (2441 bytes) to its end.
  int u0 = intrcount(UART0_IRQ), v0 = intrcount(VIRTIO0_IRQ);
  fd = open("README", O_RDONLY);
  if (fd < 0) {
    printf("intrstat: cannot open README\n");
    exit(1);
  }
  while ((n = read(fd, buf, sizeof(buf))) > 0)
    total += n;
  close(fd);
  int u1 = intrcount(UART0_IRQ), v1 = intrcount(VIRTIO0_IRQ);

  // the console: 63 dashes and a newline, in one write().
  memset(line, '-', sizeof(line) - 1);
  line[sizeof(line) - 1] = '\n';
  write(1, line, sizeof(line));
  int u2 = intrcount(UART0_IRQ), v2 = intrcount(VIRTIO0_IRQ);

  printf("intrstat: read %d bytes from README: uart +%d, virtio +%d\n", total, u1 - u0, v1 - v0);
  printf("intrstat: wrote %d bytes with one write(): uart +%d, virtio +%d\n", (int)sizeof(line),
         u2 - u1, v2 - v1);
  printf("intrstat: since boot: uart %d, virtio %d, source 0 %d\n", u2, v2, intrcount(0));
  exit(0);
}
