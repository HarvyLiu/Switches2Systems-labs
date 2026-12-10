// Course test program (lab xv6-trapcount): badptr hands the kernel five
// pointers and prints what each system call answers. write() reads from
// its pointer (the kernel's copyin), fstat() writes to its pointer
// (copyout). Each row prints "badptr: <what> <address>: <answer>".
#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/riscv.h"
#include "kernel/memlayout.h"
#include "user/user.h"

// 8 KiB of data, so that this program is bigger than init and its
// stack is not where init's is.
char big[8192];

void
row(char *what, uint64 addr, int answer)
{
  printf("badptr: %s 0x%lx: %d\n", what, addr, answer);
}

int
main(void)
{
  int fd = open("README", 0); // a file for fstat()
  int pfd[2];
  pipe(pfd); // a pipe for write(); it holds 512 bytes, enough for all rows

  uint64 text = 0;      // the first byte of this program's code
  uint64 guard = 0;     // lab: the guard page, just below this program's stack page
  uint64 trapframe = 0; // lab: this process's trapframe page (kernel/memlayout.h)
  uint64 kernel = 0;    // lab: the first byte of the kernel (kernel/memlayout.h)

  row("write from text", text, write(pfd[1], (char *)text, 4));
  row("fstat into text", text, fstat(fd, (struct stat *)text));
  row("fstat into guard", guard, fstat(fd, (struct stat *)guard));
  row("write from trapframe", trapframe, write(pfd[1], (char *)trapframe, 8));
  row("write from kernel", kernel, write(pfd[1], (char *)kernel, 8));
  exit(0);
}
