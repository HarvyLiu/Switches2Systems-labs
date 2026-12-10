/*
 * layout.h: where things are (course; link.ld makes the same layout). The
 * kernel and the tasks both include it.
 */
#ifndef LAYOUT_H
#define LAYOUT_H

#include <stdint.h>

#define MAX_TASKS   3
#define SLOT_SIZE   0x1000u                                /* 4 KiB */
#define TASK_CODE(i) (0x00012000u + ((i) - 1) * SLOT_SIZE)  /* task i's code, i = 1 to 3 */
#define TASK_MEM(i)  (0x00030000u + ((i) - 1) * SLOT_SIZE)  /* task i's memory */
#define KERNEL_DATA  0x00020000u                           /* the kernel's data starts here */

#endif
