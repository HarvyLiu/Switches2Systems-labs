/*
 * link.ld: the linker script. It tells ld where each part of a program
 * goes in the course machine's memory (the course's own map, as in
 * Part 16; it is not a standard RISC-V platform):
 *
 *   0x0001_0000  TEXT  the code only; _start comes first
 *   0x0002_0000  RAM   .rodata, .data, then .bss; the stack grows down
 *                      from the top, 0x0008_0000
 *   0xFFFF_0000  the devices (console, keyboard, exit, screen) are not
 *                memory, so they are not in MEMORY
 *
 * The loader puts the two image files straight at their addresses, so the
 * address where a section is loaded is also where it runs.
 *
 * TODO (sections-linker): finish SECTIONS (see the four TODOs below).
 * Then make, look in hello.map, and make test-sections.
 */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
  TEXT (rx) : ORIGIN = 0x00010000, LENGTH = 0x00010000
  RAM  (rw) : ORIGIN = 0x00020000, LENGTH = 0x00060000
}

SECTIONS
{
  /* The code. start.s puts _start in .text.start, so it comes first.
     gcc puts some functions in sections such as .text.startup, so
     .text.* collects those too. */
  .text : {
    KEEP(*(.text.start))
    *(.text .text.*)
    . = ALIGN(4);
    __text_end = .;           /* one past the last instruction */
  } > TEXT

  /* TODO: .rodata, the constants (gcc also uses .rodata.* and the
     small-data names .srodata and .srodata.*), in RAM. */

  /* TODO: .data, the variables that start with a value (.data, .data.*,
     and the small-data .sdata, .sdata.*), in RAM. */

  /* TODO: .bss, the variables that start at zero (.bss, .bss.*, .sbss,
     .sbss.*, and *(COMMON)), in RAM, marked (NOLOAD). Define
     __bss_start before them and __bss_end after them, both aligned
     to 4, so start.s can zero every word in between. */

  /* TODO: __stack_top, the first address after RAM (0x00080000). */

  /* Notes and comments the compiler adds; not part of the program. */
  /DISCARD/ : { *(.comment) *(.note .note.*) *(.eh_frame .eh_frame_hdr) }
}
