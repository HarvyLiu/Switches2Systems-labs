/*
 * ram.ld: everything in internal SRAM1, for an esptool elf2image image that the
 * ROM bootloader copies into RAM (TRM v1.4 7.2 "Normal Flash Boot").
 * SRAM1 is one 384 KB memory seen twice (TRM 3.3.2, Table 3.3-1): on the
 * instruction bus at 0x4038_0000 and on the data bus at 0x3FC8_0000, in the same
 * order (ESP-IDF bootloader.ld: iram_dram_offset = 0x700000). So code at
 * 0x4038_0000.. uses the same bytes as 0x3FC8_0000..; data starts 64 KB higher.
 * Everything stays below 0x3FCC_AE00, where the ROM's own buffers, stack and
 * data begin (ESP-IDF bootloader.ld lines 9-15 and its appendix).
 */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
  IRAM (rx) : ORIGIN = 0x40380000, LENGTH = 0x10000   /* = DRAM 0x3FC80000-0x3FC8FFFF */
  DRAM (rw) : ORIGIN = 0x3FC90000, LENGTH = 0x10000
}

SECTIONS
{
  .text : {
    KEEP(*(.text.start))
    KEEP(*(.text.vectors))
    *(.text .text.*)
    . = ALIGN(4);
  } > IRAM

  .rodata : { *(.rodata .rodata.* .srodata .srodata.*) . = ALIGN(4); } > DRAM
  .data : {
    __data_start = .;
    *(.data .data.* .sdata .sdata.*)
    . = ALIGN(4);
    __data_end = .;
  } > DRAM
  __data_load = __data_start;             /* the ROM already put .data where it runs */
  .bss (NOLOAD) : {
    . = ALIGN(4);
    __bss_start = .;
    *(.bss .bss.* .sbss .sbss.* COMMON)
    . = ALIGN(4);
    __bss_end = .;
  } > DRAM
  __stack_top = ORIGIN(DRAM) + LENGTH(DRAM);

  /DISCARD/ : { *(.comment) *(.note .note.*) *(.eh_frame .eh_frame_hdr) *(.riscv.attributes) }
}
