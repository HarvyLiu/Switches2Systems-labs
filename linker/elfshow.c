/*
 * elfshow.c: checkpoint A (elf). Your minild -h, -S and -s print the same
 * fields as riscv64-unknown-elf-readelf -h, -S -W and -s -W. make test-elf
 * runs both on the same files and compares them line by line, with every
 * run of spaces counted as one space.
 *
 * Each function gets the whole file: file[0] is its first byte. minild.c
 * has already checked every offset and count in it (minild.h), so you can
 * point a struct from <elf.h> at file + offset, such as
 *     const Elf32_Ehdr *eh = (const Elf32_Ehdr *)file;
 */
#include <stdio.h>

#include "minild.h"

/*
 * TODO (A): the ELF header, eight lines, in this order:
 *     Type: T                            (e_type: REL or EXEC)
 *     Machine: RISC-V                    (e_machine EM_RISCV)
 *     Entry point address: 0xX           (e_entry, printf "0x%x")
 *     Start of program headers: N        (e_phoff: bytes into the file)
 *     Start of section headers: N        (e_shoff)
 *     Number of program headers: N       (e_phnum)
 *     Number of section headers: N       (e_shnum)
 *     Section header string table index: N   (e_shstrndx)
 * where each N is a decimal number.
 */
void show_header(const uint8_t *file, size_t size)
{
    (void)file;
    (void)size;
}

/*
 * TODO (A): one line per section header, from [ 0] on:
 *     printf("  [%2d] %-17s %-16s %08x %06x %06x %2u %3u %2u\n", ...)
 * with the index, the name, the type (section_type_name), sh_addr,
 * sh_offset, sh_size, sh_link, sh_info and sh_addralign. A section's name
 * is a string in the section name table, the section whose index the ELF
 * header gives; sh_name is the name's offset inside that table.
 * Lines that do not start with [ are not compared, so you may print a
 * heading first.
 */
void show_sections(const uint8_t *file, size_t size)
{
    (void)file;
    (void)size;
}

/*
 * TODO (A): the symbol table (the section of type SHT_SYMTAB). First
 *     printf("Symbol table '%s' contains %u entries:\n", ...)
 * with the section's name and its number of entries, then one line per
 * symbol, from entry 0 on:
 *     printf("%6u: %08x %5u %-7s %-6s %4s %s\n", ...)
 * with the index, st_value, st_size, the type and the binding
 * (symbol_type_name, symbol_bind_name of ELF32_ST_TYPE and ELF32_ST_BIND
 * of st_info), the section index Ndx (UND, ABS or COM for SHN_UNDEF,
 * SHN_ABS and SHN_COMMON, otherwise the number) and the name. Symbol names
 * are in the string table whose index the symbol table's sh_link gives.
 * A SECTION symbol has no name of its own (st_name 0): print its section's
 * name instead, as readelf does.
 */
void show_symbols(const uint8_t *file, size_t size)
{
    (void)file;
    (void)size;
}
