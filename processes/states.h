/* states.h: the process states and the events that move a process
 * between them, as in the chapter's state diagram. */
#ifndef STATES_H
#define STATES_H

enum state { READY, RUNNING, BLOCKED, DONE };

enum event {
  SCHEDULED, /* the OS picks this process to run */
  TIMER,     /* a timer interrupt: the OS takes the CPU back */
  START_IO,  /* the process asks for input or output and must wait */
  IO_DONE,   /* the input or output it waited for has arrived */
  EXIT,      /* the process has finished */
};

#define ILLEGAL (-1)

/* The state after `event` happens to a process in `state`, or ILLEGAL if
 * that event cannot happen in that state. */
int next_state(int state, int event);

#endif
