/*
 * link.ld: the linker script (the course's map from Part 17; minild.c
 * has the same rules built in). It tells ld where each part of a program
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

  /* The constants. They go in RAM with the data, so TEXT holds only
     instructions. */
  .rodata : {
    *(.rodata .rodata.* .srodata .srodata.*)
  } > RAM

  /* The variables that start with a value. */
  .data : {
    *(.data .data.* .sdata .sdata.*)
  } > RAM

  /* The variables that start at zero. NOLOAD: they are in neither image
     file. (This lab's start.s does not zero them: the emulator's RAM
     already starts at zero.) */
  .bss (NOLOAD) : {
    . = ALIGN(4);
    __bss_start = .;
    *(.bss .bss.* .sbss .sbss.*)
    *(COMMON)
    . = ALIGN(4);
    __bss_end = .;
  } > RAM

  __stack_top = ORIGIN(RAM) + LENGTH(RAM);    /* 0x00080000 */

  /* Notes and comments the compiler adds; not part of the program. */
  /DISCARD/ : { *(.comment) *(.note .note.*) *(.eh_frame .eh_frame_hdr) }
}
