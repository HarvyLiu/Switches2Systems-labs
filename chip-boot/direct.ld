/*
 * direct.ld: the "direct boot" layout (TRM v1.4 7.2; espressif/esp32c3-direct-boot-example).
 * The flash image starts with the magic word 0xaedb041d twice; the ROM maps the first
 * 4 MB of flash through the cache to 0x4200_0000 (instruction bus) and 0x3C00_0000
 * (data bus, read-only) and jumps to 0x4200_0008 (direct-boot README lines 18-26).
 * Load addresses (LMA) are flash offsets from 0; run addresses (VMA) are
 *   .entry, .text   0x4200_0000 + offset   (executed from flash through the cache)
 *   .rodata         0x3C00_0000 + offset   (read from flash through the cache)
 *   .data           SRAM1, copied there by start.s from 0x3C00_0000 + its offset
 *   .bss            SRAM1, zeroed by start.s
 */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
  FLASH (r)  : ORIGIN = 0x00000000, LENGTH = 0x400000
  IROM  (rx) : ORIGIN = 0x42000000, LENGTH = 0x400000
  DROM  (r)  : ORIGIN = 0x3C000000, LENGTH = 0x400000
  DRAM  (rw) : ORIGIN = 0x3FC80000, LENGTH = 0x20000
}

SECTIONS
{
  /* Load address = run address - 0x4200_0000, also across the 256-byte alignment gap. */
  .entry : AT(0) {
    LONG(0xaedb041d) LONG(0xaedb041d)   /* flash offset 0: the direct-boot magic */
    KEEP(*(.text.start))                /* offset 8 = 0x42000008: where the ROM jumps */
  } > IROM

  .text : AT(ADDR(.text) - ORIGIN(IROM)) {
    KEEP(*(.text.vectors))
    *(.text .text.*)
    . = ALIGN(4);
  } > IROM

  _rodata_lma = ALIGN(LOADADDR(.text) + SIZEOF(.text), 16);
  .rodata (ORIGIN(DROM) + _rodata_lma) : AT(_rodata_lma) {
    *(.rodata .rodata.* .srodata .srodata.*)
    . = ALIGN(4);
  }

  _data_lma = ALIGN(LOADADDR(.rodata) + SIZEOF(.rodata), 4);
  .data : AT(_data_lma) {
    __data_start = .;
    *(.data .data.* .sdata .sdata.*)
    . = ALIGN(4);
    __data_end = .;
  } > DRAM
  __data_load = ORIGIN(DROM) + _data_lma;  /* read it back through the data cache */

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
