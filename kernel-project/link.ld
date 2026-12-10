/*
 * link.ld: the linker script of the kernel project (given). The layout is
 * this lab's own (kernel.h draws it): the kernel's code at 0x00010000, each
 * task's code in its own 4 KiB slot from 0x00012000, the kernel's data at
 * 0x00020000, and each task's memory in its own 4 KiB slot from 0x00030000.
 *
 * A task is linked into a slot by name. The Makefile renames every section
 * of the task's object file: objcopy --prefix-alloc-sections=.t1 turns
 * .text into .t1.text, .data into .t1.data, and so on (slot 1). The task's
 * entry function is in .text.entry (ulib.h), so it comes first in its slot.
 *
 * A task's .bss is put in its memory slot like .data, so its zeros are in
 * the data image: a task's memory needs no startup code.
 */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
  KTEXT (rx) : ORIGIN = 0x00010000, LENGTH = 0x2000
  UTEXT (rx) : ORIGIN = 0x00012000, LENGTH = 0x3000
  KDATA (rw) : ORIGIN = 0x00020000, LENGTH = 0x10000
  UMEM  (rw) : ORIGIN = 0x00030000, LENGTH = 0x3000
}

SECTIONS
{
  .text : {
    KEEP(*(.text.start))
    *(.text .text.*)
    . = ALIGN(4);
  } > KTEXT

  .task1 0x00012000 : { KEEP(*(.t1.text.entry)) *(.t1.text .t1.text.*) } > UTEXT
  .task2 0x00013000 : { KEEP(*(.t2.text.entry)) *(.t2.text .t2.text.*) } > UTEXT
  .task3 0x00014000 : { KEEP(*(.t3.text.entry)) *(.t3.text .t3.text.*) } > UTEXT
  /* Where each slot's code ends: the kernel runs a slot only if it has code. */
  __task1_end = 0x00012000 + SIZEOF(.task1);
  __task2_end = 0x00013000 + SIZEOF(.task2);
  __task3_end = 0x00014000 + SIZEOF(.task3);

  .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } > KDATA
  .data : { *(.data .data.* .sdata .sdata.*) } > KDATA
  .bss (NOLOAD) : {
    . = ALIGN(4);
    __bss_start = .;
    *(.bss .bss.* .sbss .sbss.* COMMON)
    . = ALIGN(16);
    __bss_end = .;
    . += 0x800;                  /* 2 KiB: the boot stack, for kmain */
    __boot_stack_top = .;
  } > KDATA

  .mem1 0x00030000 : { *(.t1.rodata* .t1.srodata* .t1.data* .t1.sdata* .t1.sbss* .t1.bss*) } > UMEM
  .mem2 0x00031000 : { *(.t2.rodata* .t2.srodata* .t2.data* .t2.sdata* .t2.sbss* .t2.bss*) } > UMEM
  .mem3 0x00032000 : { *(.t3.rodata* .t3.srodata* .t3.data* .t3.sdata* .t3.sbss* .t3.bss*) } > UMEM

  ASSERT(SIZEOF(.text) <= 0x2000, "the kernel's code is more than 8 KiB")
  ASSERT(SIZEOF(.task1) <= 0x1000 && SIZEOF(.task2) <= 0x1000 && SIZEOF(.task3) <= 0x1000,
         "a task's code is more than its 4 KiB slot")
  ASSERT(SIZEOF(.mem1) <= 0xc00 && SIZEOF(.mem2) <= 0xc00 && SIZEOF(.mem3) <= 0xc00,
         "a task's data leaves less than 1 KiB of its 4 KiB slot for its stack")

  /DISCARD/ : { *(.comment) *(.note .note.*) *(.eh_frame .eh_frame_hdr) }
}
