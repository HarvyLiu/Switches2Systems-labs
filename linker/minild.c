/*
 * minild.c: the given part of minild, the course's tiny static linker
 * (Part 35). You do not need to change this file; elfshow.c and link.c
 * are yours (minild.h says what each function must do).
 *
 *   ./minild -h FILE         the ELF header           (checkpoint A)
 *   ./minild -S FILE         the section headers      (checkpoint A)
 *   ./minild -s FILE         the symbol table         (checkpoint A)
 *   ./minild -m FILE.o...    the link map: every global symbol's address
 *   ./minild -o NAME [-t] FILE.o...
 *                            link the files into NAME.text.bin and
 *                            NAME.data.bin, the two image files your
 *                            emulator loads; -t prints each relocation
 *                            entry as it is applied
 *   ./minild -F FILE         run the field writers on the lines of FILE
 *                            (tests/fields.txt; make test-fields)
 *
 * The map is the course's link.ld, built in: .text at 0x10000 (start.s's
 * .text.start first, then every .text and .text.* section, file by file),
 * then .rodata, .data and .bss in RAM from 0x20000, and __text_end,
 * __bss_start, __bss_end and __stack_top as link.ld sets them. Like ld,
 * each section goes at the next address that is a multiple of its
 * alignment. Unlike ld, minild does not relax (link with ld --no-relax to
 * compare), does not merge equal strings from different files, and does
 * not take COMMON symbols (gcc's default, -fno-common, makes none).
 *
 * Exit status: 0, 1 when the link fails (the reasons go to stderr), 2 for
 * a bad command line or a file that is not a usable RV32 ELF file.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "minild.h"

#define MAX_FILE   (16u << 20)    /* the largest input file: 16 MiB */
#define MAX_OBJ    32             /* object files in one link */
#define MAX_SEC    64             /* sections in one object file */
#define MAX_GLOBAL 1024           /* global symbols in one link */

#define TEXT_BASE  0x00010000u
#define TEXT_SIZE  0x00010000u
#define RAM_BASE   0x00020000u
#define RAM_SIZE   0x00060000u

/* ---------------------------------------------------------------- files */

/* The whole file in a malloc'd buffer; exits 2 if it cannot be read. */
static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        perror(path);
        exit(2);
    }
    size_t cap = 4096, n = 0;
    uint8_t *buf = malloc(cap);
    for (;;) {
        if (!buf) {
            fprintf(stderr, "minild: out of memory\n");
            exit(2);
        }
        n += fread(buf + n, 1, cap - n, f);
        if (n < cap) break;
        if (cap >= MAX_FILE) {
            fprintf(stderr, "minild: %s: larger than %u bytes\n", path, MAX_FILE);
            exit(2);
        }
        cap *= 2;
        buf = realloc(buf, cap);
    }
    if (ferror(f)) {
        perror(path);
        exit(2);
    }
    fclose(f);
    *size = n;
    return buf;
}

/* Does [off, off + len) lie inside a file of size bytes? */
static int inside(size_t size, uint32_t off, uint32_t len)
{
    return off <= size && len <= size - off;
}

/*
 * Check everything elfshow.c and the linker read, so that no count or
 * offset from the file can send them outside it. NULL if the file is fine,
 * otherwise what is wrong with it.
 */
static const char *check_elf(const uint8_t *file, size_t size)
{
    if (size < sizeof(Elf32_Ehdr) || memcmp(file, ELFMAG, SELFMAG) != 0) return "not an ELF file";
    const Elf32_Ehdr *eh = (const Elf32_Ehdr *)file;
    if (eh->e_ident[EI_CLASS] != ELFCLASS32) return "not a 32-bit ELF file (ELFCLASS32)";
    if (eh->e_ident[EI_DATA] != ELFDATA2LSB) return "not little endian";
    if (eh->e_phnum && (eh->e_phentsize != sizeof(Elf32_Phdr) ||
                        !inside(size, eh->e_phoff, (uint32_t)eh->e_phnum * sizeof(Elf32_Phdr))))
        return "program headers outside the file";
    if (eh->e_shnum == 0 || eh->e_shnum > MAX_SEC) return "no section headers, or too many for minild";
    if (eh->e_shentsize != sizeof(Elf32_Shdr) || eh->e_shoff % 4 ||
        !inside(size, eh->e_shoff, (uint32_t)eh->e_shnum * sizeof(Elf32_Shdr)))
        return "section headers outside the file";
    const Elf32_Shdr *sh = (const Elf32_Shdr *)(file + eh->e_shoff);
    if (eh->e_shstrndx == 0 || eh->e_shstrndx >= eh->e_shnum) return "no section name table";
    for (int i = 0; i < eh->e_shnum; i++) {
        const Elf32_Shdr *s = &sh[i];
        /* SHT_NULL too: section 0 has offset 0 and size 0, and minild
           copies any ALLOC section, whatever its type. */
        if (s->sh_type != SHT_NOBITS && !inside(size, s->sh_offset, s->sh_size))
            return "a section outside the file";
        if (s->sh_type == SHT_STRTAB && (s->sh_size == 0 || file[s->sh_offset + s->sh_size - 1] != 0))
            return "a string table that does not end with a zero byte";
    }
    const Elf32_Shdr *names = &sh[eh->e_shstrndx];
    if (names->sh_type != SHT_STRTAB) return "the section name table is not a string table";
    int symtabs = 0;
    for (int i = 0; i < eh->e_shnum; i++) {
        const Elf32_Shdr *s = &sh[i];
        if (s->sh_name >= names->sh_size) return "a section name outside the name table";
        if (s->sh_type == SHT_SYMTAB) {
            /* One symbol table: the linker reads only one (load). */
            if (++symtabs > 1) return "more than one symbol table";
            if (s->sh_entsize != sizeof(Elf32_Sym) || s->sh_size % sizeof(Elf32_Sym) || s->sh_offset % 4)
                return "a bad symbol table";
            if (s->sh_link == 0 || s->sh_link >= eh->e_shnum || sh[s->sh_link].sh_type != SHT_STRTAB)
                return "a symbol table without a string table";
            const Elf32_Sym *sym = (const Elf32_Sym *)(file + s->sh_offset);
            for (uint32_t k = 0; k < s->sh_size / sizeof(Elf32_Sym); k++) {
                if (sym[k].st_name >= sh[s->sh_link].sh_size) return "a symbol name outside the string table";
                /* Every index names a section, but SHN_ABS and SHN_COMMON;
                   a SECTION symbol names a real one (not 0, not SHN_ABS). */
                uint16_t ndx = sym[k].st_shndx;
                if (ndx >= eh->e_shnum && ndx != SHN_ABS && ndx != SHN_COMMON)
                    return "a symbol in a section that does not exist";
                if (ELF32_ST_TYPE(sym[k].st_info) == STT_SECTION && (ndx == SHN_UNDEF || ndx >= eh->e_shnum))
                    return "a section symbol without its section";
            }
        }
        if (s->sh_type == SHT_RELA) {
            if (s->sh_entsize != sizeof(Elf32_Rela) || s->sh_size % sizeof(Elf32_Rela) || s->sh_offset % 4)
                return "a bad relocation section";
            if (s->sh_link == 0 || s->sh_link >= eh->e_shnum || sh[s->sh_link].sh_type != SHT_SYMTAB ||
                s->sh_info == 0 || s->sh_info >= eh->e_shnum)
                return "a relocation section without its symbol table or section";
            const Elf32_Rela *r = (const Elf32_Rela *)(file + s->sh_offset);
            uint32_t nsym = sh[s->sh_link].sh_size / sizeof(Elf32_Sym);
            for (uint32_t k = 0; k < s->sh_size / sizeof(Elf32_Rela); k++)
                if (ELF32_R_SYM(r[k].r_info) >= nsym || !inside(sh[s->sh_info].sh_size, r[k].r_offset, 4))
                    return "a relocation entry outside its section or symbol table";
        }
    }
    return NULL;
}

/* ---------------------------------------------------------------- names */

const char *section_type_name(uint32_t t)
{
    static char other[16];
    switch (t) {
    case SHT_NULL: return "NULL";
    case SHT_PROGBITS: return "PROGBITS";
    case SHT_SYMTAB: return "SYMTAB";
    case SHT_STRTAB: return "STRTAB";
    case SHT_RELA: return "RELA";
    case SHT_HASH: return "HASH";
    case SHT_DYNAMIC: return "DYNAMIC";
    case SHT_NOTE: return "NOTE";
    case SHT_NOBITS: return "NOBITS";
    case SHT_REL: return "REL";
    case SHT_DYNSYM: return "DYNSYM";
    case SHT_INIT_ARRAY: return "INIT_ARRAY";
    case SHT_FINI_ARRAY: return "FINI_ARRAY";
    case SHT_GROUP: return "GROUP";
    case SHT_RISCV_ATTRIBUTES: return "RISCV_ATTRIBUTES";
    }
    snprintf(other, sizeof other, "0x%x", t);
    return other;
}

const char *symbol_type_name(unsigned t)
{
    static const char *n[] = {"NOTYPE", "OBJECT", "FUNC", "SECTION", "FILE", "COMMON", "TLS"};
    return t < sizeof n / sizeof n[0] ? n[t] : "?";
}

const char *symbol_bind_name(unsigned b)
{
    static const char *n[] = {"LOCAL", "GLOBAL", "WEAK"};
    return b < sizeof n / sizeof n[0] ? n[b] : "?";
}

static const char *reloc_name(unsigned t)
{
    static char other[32];
    switch (t) {
    case R_RISCV_32: return "R_RISCV_32";
    case R_RISCV_BRANCH: return "R_RISCV_BRANCH";
    case R_RISCV_JAL: return "R_RISCV_JAL";
    case R_RISCV_CALL: return "R_RISCV_CALL";
    case R_RISCV_CALL_PLT: return "R_RISCV_CALL_PLT";
    case R_RISCV_PCREL_HI20: return "R_RISCV_PCREL_HI20";
    case R_RISCV_PCREL_LO12_I: return "R_RISCV_PCREL_LO12_I";
    case R_RISCV_PCREL_LO12_S: return "R_RISCV_PCREL_LO12_S";
    case R_RISCV_HI20: return "R_RISCV_HI20";
    case R_RISCV_LO12_I: return "R_RISCV_LO12_I";
    case R_RISCV_LO12_S: return "R_RISCV_LO12_S";
    case R_RISCV_RELAX: return "R_RISCV_RELAX";
    }
    snprintf(other, sizeof other, "type %u", t);
    return other;
}

/* ---------------------------------------------------------------- words */

uint32_t read32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

void write32(uint8_t *p, uint32_t v)
{
    p[0] = v;
    p[1] = v >> 8;
    p[2] = v >> 16;
    p[3] = v >> 24;
}

/* ---------------------------------------------------------------- objects */

struct obj {
    const char *name;
    uint8_t *file;
    size_t size;
    const Elf32_Ehdr *eh;
    const Elf32_Shdr *sh;       /* the section headers */
    const char *shstr;          /* the section names */
    const Elf32_Sym *sym;       /* the symbol table */
    uint32_t nsym;
    const char *str;            /* the symbol names */
    uint32_t addr[MAX_SEC];     /* where each section goes */
    int placed[MAX_SEC];        /* 1 once it has an address */
};

static struct obj objs[MAX_OBJ];
static int nobj;
static int errors;

/* A link error: print it, keep going, and fail at the end. */
static void link_error(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "minild: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    errors++;
}

static void load(const char *path)
{
    if (nobj == MAX_OBJ) {
        fprintf(stderr, "minild: more than %d files\n", MAX_OBJ);
        exit(2);
    }
    struct obj *o = &objs[nobj++];
    o->name = path;
    o->file = read_file(path, &o->size);
    const char *why = check_elf(o->file, o->size);
    o->eh = (const Elf32_Ehdr *)o->file;
    if (!why && (o->eh->e_type != ET_REL || o->eh->e_machine != EM_RISCV)) why = "not an RISC-V object file (ET_REL)";
    if (why) {
        fprintf(stderr, "minild: %s: %s\n", path, why);
        exit(2);
    }
    o->sh = (const Elf32_Shdr *)(o->file + o->eh->e_shoff);
    o->shstr = (const char *)o->file + o->sh[o->eh->e_shstrndx].sh_offset;
    for (int i = 0; i < o->eh->e_shnum; i++)
        if (o->sh[i].sh_type == SHT_SYMTAB) {
            o->sym = (const Elf32_Sym *)(o->file + o->sh[i].sh_offset);
            o->nsym = o->sh[i].sh_size / sizeof(Elf32_Sym);
            o->str = (const char *)o->file + o->sh[o->sh[i].sh_link].sh_offset;
        }
    if (!o->sym) {
        fprintf(stderr, "minild: %s: no symbol table\n", path);
        exit(2);
    }
}

static const char *section_name(const struct obj *o, int i) { return o->shstr + o->sh[i].sh_name; }

/* A symbol's name; a section symbol has none, so it gets its section's. */
static const char *symbol_name(const struct obj *o, const Elf32_Sym *s)
{
    if (ELF32_ST_TYPE(s->st_info) == STT_SECTION && s->st_shndx < o->eh->e_shnum)
        return section_name(o, s->st_shndx);
    return o->str + s->st_name;
}

/* ---------------------------------------------------------------- layout */

static uint8_t text[TEXT_SIZE], data[RAM_SIZE];
static uint32_t text_end, data_end, bss_start, bss_end;

/* Is the section name n "base", or (with dot_star) "base.<anything>"? */
static int matches(const char *n, const char *base, int dot_star)
{
    size_t k = strlen(base);
    return strncmp(n, base, k) == 0 && (n[k] == 0 || (dot_star && n[k] == '.'));
}

/* One line of link.ld's SECTIONS, such as *(.data .data.* .sdata .sdata.*). */
struct pattern { const char *names[4]; int dot_star; };

static int in_pattern(const char *n, const struct pattern *p)
{
    for (int k = 0; k < 4 && p->names[k]; k++)
        if (matches(n, p->names[k], p->dot_star)) return 1;
    return 0;
}

static uint32_t align_up(uint32_t v, uint32_t a) { return a > 1 ? (v + a - 1) & ~(a - 1) : v; }

/* The largest alignment of the input sections a pattern takes: the output
   section starts at a multiple of it, as in ld. */
static uint32_t max_align(const struct pattern *p)
{
    uint32_t a = 1;
    for (int f = 0; f < nobj; f++)
        for (int i = 1; i < objs[f].eh->e_shnum; i++) {
            const Elf32_Shdr *s = &objs[f].sh[i];
            if ((s->sh_flags & SHF_ALLOC) && in_pattern(section_name(&objs[f], i), p) && s->sh_addralign > a)
                a = s->sh_addralign;
        }
    return a;
}

/* Give every input section the pattern takes an address from at on, file
   by file and, in each file, in section header order; copy its bytes into
   out (which starts at base) unless it is NOBITS. Returns the next free
   address. */
static uint32_t place(uint32_t at, uint8_t *out, uint32_t base, uint32_t limit, const struct pattern *p)
{
    for (int f = 0; f < nobj; f++) {
        struct obj *o = &objs[f];
        for (int i = 1; i < o->eh->e_shnum; i++) {
            const Elf32_Shdr *s = &o->sh[i];
            if (!(s->sh_flags & SHF_ALLOC) || o->placed[i] || !in_pattern(section_name(o, i), p)) continue;
            at = align_up(at, s->sh_addralign);
            if (s->sh_size > limit || at - base > limit - s->sh_size) {
                fprintf(stderr, "minild: %s: %s does not fit in memory\n", o->name, section_name(o, i));
                exit(1);
            }
            o->addr[i] = at;
            o->placed[i] = 1;
            if (s->sh_type != SHT_NOBITS) memcpy(out + (at - base), o->file + s->sh_offset, s->sh_size);
            at += s->sh_size;
        }
    }
    return at;
}

static const struct pattern START = {{".text.start"}, 0};
static const struct pattern TEXT = {{".text"}, 1};
static const struct pattern RODATA = {{".rodata", ".srodata"}, 1};
static const struct pattern DATA = {{".data", ".sdata"}, 1};
static const struct pattern BSS = {{".bss", ".sbss"}, 1};
static const struct pattern DISCARD = {{".comment", ".note", ".eh_frame", ".eh_frame_hdr"}, 1};

static void layout(void)
{
    uint32_t at = place(TEXT_BASE, text, TEXT_BASE, TEXT_SIZE, &START);
    at = place(at, text, TEXT_BASE, TEXT_SIZE, &TEXT);
    text_end = align_up(at, 4);
    at = align_up(RAM_BASE, max_align(&RODATA));
    at = place(at, data, RAM_BASE, RAM_SIZE, &RODATA);
    at = align_up(at, max_align(&DATA));
    at = place(at, data, RAM_BASE, RAM_SIZE, &DATA);
    data_end = at;
    at = align_up(align_up(at, max_align(&BSS)), 4);
    bss_start = at;
    at = place(at, data, RAM_BASE, RAM_SIZE, &BSS);
    bss_end = align_up(at, 4);
    for (int f = 0; f < nobj; f++)
        for (int i = 1; i < objs[f].eh->e_shnum; i++) {
            const Elf32_Shdr *s = &objs[f].sh[i];
            if ((s->sh_flags & SHF_ALLOC) && s->sh_size && !objs[f].placed[i] &&
                !in_pattern(section_name(&objs[f], i), &DISCARD))
                link_error("%s: section %s has no place in link.ld's map", objs[f].name, section_name(&objs[f], i));
        }
}

/* ---------------------------------------------------------------- symbols */

static struct global globals[MAX_GLOBAL];
static int nglobal;

struct global *find_global(const char *name)
{
    for (int i = 0; i < nglobal; i++)
        if (strcmp(globals[i].name, name) == 0) return &globals[i];
    return NULL;
}

struct global *add_global(const char *name)
{
    if (nglobal == MAX_GLOBAL) {
        fprintf(stderr, "minild: more than %d global symbols\n", MAX_GLOBAL);
        exit(2);
    }
    struct global *g = &globals[nglobal++];
    memset(g, 0, sizeof *g);
    g->name = name;
    return g;
}

void multiple_definition(const char *name, const char *file, const char *first_file)
{
    link_error("%s: multiple definition of `%s'; %s: first defined here", file, name, first_file);
}

/* The names link.ld sets (they are not in any object file). */
static void script_symbol(const char *name, uint32_t addr)
{
    struct global *g = add_global(name);
    g->addr = addr;
    g->defined = 1;
    g->file = "link.ld";
}

static void resolve(void)
{
    script_symbol("__text_end", text_end);
    script_symbol("__bss_start", bss_start);
    script_symbol("__bss_end", bss_end);
    script_symbol("__stack_top", RAM_BASE + RAM_SIZE);
    for (int f = 0; f < nobj; f++) {
        struct obj *o = &objs[f];
        for (uint32_t k = 1; k < o->nsym; k++) {
            const Elf32_Sym *s = &o->sym[k];
            const char *name = o->str + s->st_name;
            if (ELF32_ST_BIND(s->st_info) == STB_LOCAL) continue;
            if (s->st_shndx == SHN_UNDEF) {
                if (!find_global(name)) add_global(name);
            } else if (s->st_shndx == SHN_COMMON) {
                link_error("%s: `%s' is a COMMON symbol (minild needs -fno-common)", o->name, name);
            } else {
                uint32_t addr = s->st_shndx == SHN_ABS ? s->st_value : o->addr[s->st_shndx] + s->st_value;
                define(name, addr, ELF32_ST_BIND(s->st_info) == STB_WEAK, o->name);
            }
        }
    }
    /* Every strong name a file uses must now be defined somewhere. */
    for (int f = 0; f < nobj; f++) {
        struct obj *o = &objs[f];
        for (uint32_t k = 1; k < o->nsym; k++) {
            const Elf32_Sym *s = &o->sym[k];
            if (s->st_shndx != SHN_UNDEF || ELF32_ST_BIND(s->st_info) != STB_GLOBAL) continue;
            const struct global *g = find_global(o->str + s->st_name);
            if (!g || !g->defined) link_error("%s: undefined reference to `%s'", o->name, o->str + s->st_name);
        }
    }
}

/* S: the address of symbol k of object o; 0 for an undefined weak one. */
static uint32_t symbol_value(const struct obj *o, uint32_t k)
{
    const Elf32_Sym *s = &o->sym[k];
    if (ELF32_ST_BIND(s->st_info) == STB_LOCAL) {
        if (s->st_shndx == SHN_ABS) return s->st_value;
        return s->st_shndx < o->eh->e_shnum ? o->addr[s->st_shndx] + s->st_value : 0;
    }
    const struct global *g = find_global(o->str + s->st_name);
    return g && g->defined ? g->addr : 0;
}

/* ---------------------------------------------------------------- relocations */

/* The image bytes at address a, if [a, a + len) is inside an image. */
static uint8_t *image_at(uint32_t a, uint32_t len)
{
    if (a >= TEXT_BASE && a < text_end && len <= text_end - a) return &text[a - TEXT_BASE];
    if (a >= RAM_BASE && a < data_end && len <= data_end - a) return &data[a - RAM_BASE];
    return NULL;
}

/* The value a PCREL_LO12 entry needs: S is the label on its auipc, whose
   own PCREL_HI20 entry (in the same relocation section) says what the
   pair reaches: its S + A - P. */
static int pcrel_pair(const struct obj *o, const Elf32_Shdr *rs, uint32_t label, uint32_t *value)
{
    const Elf32_Rela *rel = (const Elf32_Rela *)(o->file + rs->sh_offset);
    uint32_t n = rs->sh_size / sizeof(Elf32_Rela);
    for (uint32_t m = 0; m < n; m++)
        if (ELF32_R_TYPE(rel[m].r_info) == R_RISCV_PCREL_HI20 && o->addr[rs->sh_info] + rel[m].r_offset == label) {
            *value = symbol_value(o, ELF32_R_SYM(rel[m].r_info)) + rel[m].r_addend - label;
            return 1;
        }
    return 0;
}

static void apply_all(int trace)
{
    for (int f = 0; f < nobj; f++) {
        struct obj *o = &objs[f];
        for (int r = 1; r < o->eh->e_shnum; r++) {
            const Elf32_Shdr *rs = &o->sh[r];
            if (rs->sh_type != SHT_RELA || !o->placed[rs->sh_info]) continue;
            const Elf32_Rela *rel = (const Elf32_Rela *)(o->file + rs->sh_offset);
            for (uint32_t j = 0; j < rs->sh_size / sizeof(Elf32_Rela); j++) {
                unsigned type = ELF32_R_TYPE(rel[j].r_info);
                uint32_t k = ELF32_R_SYM(rel[j].r_info);
                const char *target = section_name(o, rs->sh_info);
                if (type == R_RISCV_RELAX) continue;    /* minild never relaxes */
                uint32_t P = o->addr[rs->sh_info] + rel[j].r_offset;
                uint32_t S = symbol_value(o, k), A = rel[j].r_addend;
                uint32_t len = type == R_RISCV_CALL || type == R_RISCV_CALL_PLT ? 8 : 4;
                uint8_t *where = image_at(P, len);
                if (!where) {
                    link_error("%s: %s+0x%x: %s outside the image", o->name, target, rel[j].r_offset, reloc_name(type));
                    continue;
                }
                uint32_t v;
                if (type == R_RISCV_PCREL_HI20) {
                    write32(where, u_type(read32(where), S + A - P));
                } else if (type == R_RISCV_PCREL_LO12_I || type == R_RISCV_PCREL_LO12_S) {
                    if (!pcrel_pair(o, rs, S, &v)) {
                        link_error("%s: %s+0x%x: no R_RISCV_PCREL_HI20 at 0x%08x", o->name, target, rel[j].r_offset, S);
                        continue;
                    }
                    write32(where, type == R_RISCV_PCREL_LO12_I ? i_type(read32(where), v) : s_type(read32(where), v));
                } else if (relocate(type, P, S, A, where) != 0) {
                    link_error("%s: %s+0x%x: relocation %s not handled", o->name, target, rel[j].r_offset, reloc_name(type));
                    continue;
                }
                if (trace)
                    printf("P=%08x %-20s S=%08x A=%-4d %-12s %s %s+0x%x\n", P, reloc_name(type), S, (int32_t)A,
                           symbol_name(o, &o->sym[k]), o->name, target, rel[j].r_offset);
            }
        }
    }
}

/* ---------------------------------------------------------------- output */

static void save(const char *name, const char *ext, const uint8_t *b, uint32_t n)
{
    char path[512];
    snprintf(path, sizeof path, "%s.%s", name, ext);
    FILE *f = fopen(path, "wb");
    if (!f || fwrite(b, 1, n, f) != n || fclose(f) != 0) {
        perror(path);
        exit(1);
    }
}

static int by_address(const void *a, const void *b)
{
    const struct global *x = a, *y = b;
    if (x->addr != y->addr) return x->addr < y->addr ? -1 : 1;
    return strcmp(x->name, y->name);
}

/* -F: each line "w INSN VALUE WANT  # note" runs field writer w (u, i, s,
   b or j); minild prints the line's first four words and what it got. */
static int field_lines(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        perror(path);
        return 2;
    }
    char line[256], w;
    unsigned insn, value, want;
    while (fgets(line, sizeof line, f))
        if (sscanf(line, " %c %x %x %x", &w, &insn, &value, &want) == 4 && w != '#') {
            uint32_t got = w == 'u' ? u_type(insn, value) : w == 'i' ? i_type(insn, value)
                         : w == 's' ? s_type(insn, value) : w == 'b' ? b_type(insn, value)
                         : w == 'j' ? j_type(insn, value) : 0;
            printf("%c %08x %08x %08x %08x\n", w, insn, value, want, got);
        }
    fclose(f);
    return 0;
}

static void usage(void)
{
    fprintf(stderr,
            "usage: ./minild -h FILE | -S FILE | -s FILE    show an ELF file\n"
            "       ./minild -m FILE.o...                   the link map\n"
            "       ./minild -o NAME [-t] FILE.o...         link into NAME.text.bin and NAME.data.bin\n"
            "       ./minild -F FILE                        run the field writers on FILE\n");
    exit(2);
}

int main(int argc, char **argv)
{
    if (argc < 3) usage();
    const char *opt = argv[1];
    if (!strcmp(opt, "-h") || !strcmp(opt, "-S") || !strcmp(opt, "-s")) {
        if (argc != 3) usage();
        size_t size;
        uint8_t *file = read_file(argv[2], &size);
        const char *why = check_elf(file, size);
        if (why) {
            fprintf(stderr, "minild: %s: %s\n", argv[2], why);
            free(file);
            return 2;
        }
        if (opt[1] == 'h') show_header(file, size);
        else if (opt[1] == 'S') show_sections(file, size);
        else show_symbols(file, size);
        free(file);
        return 0;
    }
    if (!strcmp(opt, "-F")) return argc == 3 ? field_lines(argv[2]) : (usage(), 2);
    int map = !strcmp(opt, "-m"), trace = 0, first = 2;
    const char *out = NULL;
    if (!map) {
        if (strcmp(opt, "-o")) usage();
        out = argv[2];
        first = 3;
        if (argc > first && !strcmp(argv[first], "-t")) trace = 1, first++;
    }
    if (first >= argc) usage();
    for (int i = first; i < argc; i++) load(argv[i]);
    layout();
    resolve();
    if (map) {
        if (errors) return 1;
        struct global *sorted = malloc(sizeof globals);
        int n = 0;
        for (int i = 0; i < nglobal; i++)
            if (globals[i].defined) sorted[n++] = globals[i];
        qsort(sorted, n, sizeof *sorted, by_address);
        for (int i = 0; i < n; i++) printf("%08x %s\n", sorted[i].addr, sorted[i].name);
        free(sorted);
        return 0;
    }
    if (!errors) apply_all(trace);
    if (errors) return 1;
    save(out, "text.bin", text, text_end - TEXT_BASE);
    save(out, "data.bin", data, data_end - RAM_BASE);
    return 0;
}
