// Lab scheduling-policies (a course file): what getpinfo() reports, one
// entry per slot of the kernel's process table, proc[]. Include
// kernel/param.h first (for NPROC).
#ifndef PSTAT_H
#define PSTAT_H

struct pstat {
  int inuse[NPROC];   // 1 if the slot holds a process, else 0
  int pid[NPROC];     // the process's ID
  int tickets[NPROC]; // its lottery tickets
  int ticks[NPROC];   // timer ticks that ended one of its time slices
};

#endif
