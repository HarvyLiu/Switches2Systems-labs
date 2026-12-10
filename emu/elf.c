/*
 * elf.c: Part 35 (loading), a loader for ELF executables. It is not in the
 * build until you add it to SRCS in the Makefile; then main.c calls
 * load_elf for a file name that ends in .elf:
 *
 *   ./emu [-d] [-r] [-u] [-n STEPS] NAME.elf [SCREEN.bin]
 *
 * An ELF executable says itself where its bytes go. Its program header
 * table lists segments; each PT_LOAD segment is p_filesz bytes of the file,
 * starting at p_offset, copied to address p_vaddr, then zeros up to
 * p_memsz bytes (that is where .bss is). Other program headers, such as
 * RISCV_ATTRIBUTES, are not loaded. The ELF header's e_entry is where the
 * program starts. (The System V ABI, chapters 4 and 5, and the RISC-V ELF
 * psABI, which gives EM_RISCV 243.)
 *
 * The course machine adds its own rules: exactly one executable segment,
 * at TEXT_BASE, a whole number of 4-byte words and at most MAX_TEXT bytes:
 * it becomes the text, so it sets text_end (the stop rule and the fetch
 * and store checks use it). Every segment fits inside RAM, and the entry
 * point is an instruction of the text.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu.h"

#define MAX_ELF (1u << 20) /* course: an ELF file of at most 1 MiB */

/* Offsets of the fields in the ELF header (Elf32_Ehdr, 52 bytes). */
#define EH_TYPE      16
#define EH_MACHINE   18
#define EH_ENTRY     24
#define EH_PHOFF     28
#define EH_PHENTSIZE 42
#define EH_PHNUM     44
#define EH_SIZE      52

/* Offsets of the fields in one program header (Elf32_Phdr, 32 bytes). */
#define PH_TYPE   0
#define PH_OFFSET 4
#define PH_VADDR  8
#define PH_FILESZ 16
#define PH_MEMSZ  20
#define PH_FLAGS  24
#define PH_SIZE   32

#define ELFCLASS32  1   /* e_ident[4]: 32-bit */
#define ELFDATA2LSB 1   /* e_ident[5]: little-endian */
#define ET_EXEC     2   /* e_type: an executable (1 is an object file) */
#define EM_RISCV    243 /* e_machine */
#define PT_LOAD     1   /* p_type */
#define PF_X        1   /* p_flags: executable */

/* Little-endian fields, as read_le in mem.c reads RAM. */
static uint32_t get16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* Say why the file cannot be loaded, as printf would, then return -1:
   refuse(path, "segment %u goes past the end of the file", i) prints
   "emu: PATH: segment 2 goes past the end of the file". */
__attribute__((format(printf, 2, 3)))
static int refuse(const char *path, const char *format, ...)
{
    va_list args;
    fprintf(stderr, "emu: %s: ", path);
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fprintf(stderr, "\n");
    return -1;
}

/*
 * Read the whole file at path into a new buffer from malloc, exactly as
 * big as the file, so that AddressSanitizer stops any read past its end.
 * It grows the buffer as the vector of Part 14 grows. Returns the buffer
 * (free it) and its size in *size, or NULL after saying why.
 */
static uint8_t *read_all(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        perror(path);
        return NULL;
    }
    size_t cap = 4096, n = 0, got;
    uint8_t *buf = malloc(cap);
    while (buf != NULL && (got = fread(buf + n, 1, cap - n, f)) > 0) {
        n += got;
        if (n == cap) {
            uint8_t *bigger = cap < MAX_ELF ? realloc(buf, cap * 2) : NULL;
            if (bigger == NULL)
                free(buf); /* too big, or out of memory */
            buf = bigger;
            cap *= 2;
        }
    }
    int failed = buf == NULL || ferror(f);
    fclose(f);
    if (failed) {
        free(buf);
        refuse(path, "cannot read it, or it is bigger than %u bytes", (unsigned)MAX_ELF);
        return NULL;
    }
    uint8_t *exact = realloc(buf, n > 0 ? n : 1); /* shrink to fit */
    if (exact == NULL) {
        free(buf);
        return NULL;
    }
    *size = n;
    return exact;
}

static int load(Cpu *c, const char *path, const uint8_t *file, size_t size, uint32_t *entry);

/* Load the ELF file at path into RAM and set c->text_end and *entry.
   Returns 0, or -1 after saying why. */
int load_elf(Cpu *c, const char *path, uint32_t *entry)
{
    size_t size;
    uint8_t *file = read_all(path, &size);
    if (file == NULL)
        return -1;
    int result = load(c, path, file, size, entry);
    free(file);
    return result;
}

/*
 * Check the file's headers and copy its segments into RAM. The file is
 * file[0] to file[size - 1]. Return 0, or refuse(path, ...) at the first
 * problem.
 *
 * TODO elf: write it.
 *   - The ELF header: at least EH_SIZE bytes, the magic number 0x7f 'E'
 *     'L' 'F', then class, data encoding, machine and type as above.
 *   - The program header table: entries of PH_SIZE bytes, all of them
 *     inside the file.
 *   - Each PT_LOAD segment: p_filesz no more than p_memsz, its bytes
 *     inside the file, the whole segment inside RAM. The executable one
 *     follows the course's rules above and sets c->text_end. Copy p_filesz
 *     bytes to c->ram[p_vaddr], then zero the rest of p_memsz.
 *   - After the loop: there was an executable segment, and e_entry is a
 *     multiple of 4 inside the text. Set *entry.
 * Write every check, the file checks and the RAM check, so that no sum can
 * wrap around, as mem.c does: an offset or address near 0xffffffff plus a
 * size comes out small.
 */
static int load(Cpu *c, const char *path, const uint8_t *file, size_t size, uint32_t *entry)
{
    (void)c;
    (void)file;
    (void)size;
    (void)entry;
    (void)get16;
    (void)get32;
    return refuse(path, "cannot load it yet: load in elf.c is not written");
}
