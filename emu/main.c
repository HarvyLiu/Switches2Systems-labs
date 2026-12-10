/*
 * main.c: the emulator's command line.
 *
 *   ./emu [-d] [-r] [-n STEPS] NAME.text.bin [NAME.data.bin [SCREEN.bin]]
 *
 *   -d          print the disassembly of the text, then stop (emu-decode)
 *   -r          print the registers when the program stops (emu-alu)
 *   -n STEPS    stop after STEPS instructions (default 100000000)
 *   SCREEN.bin  where to write the screen when the program stops
 *               (4096 bytes: 32 x 32 little-endian 0x00RRGGBB words)
 *
 * What the program prints on the console goes to standard output. If the
 * program faults, the reason goes to standard error. The exit status is
 * 0 when the program finished, the exit code it stored to EXIT (Part 17),
 * 1 after a fault, ecall, ebreak or the step limit, and 2 if the image
 * could not be loaded.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu.h"
#include "decode.h"

/* About 520 KiB: too big for the stack, so it lives here. Like every
   static variable, it starts out all zeros. */
static Cpu cpu;

static void usage(void)
{
    fprintf(stderr,
            "usage: ./emu [-d] [-r] [-n STEPS] NAME.text.bin [NAME.data.bin [SCREEN.bin]]\n"
            "  -d          print the disassembly of the text, then stop\n"
            "  -r          print the registers when the program stops\n"
            "  -n STEPS    stop after STEPS instructions (default 100000000)\n"
            "  SCREEN.bin  write the screen to this file when the program stops\n");
}

/* One line per word of the text: address, word, assembly. */
static void print_disassembly(const Cpu *c)
{
    char text[80];
    for (uint32_t addr = TEXT_BASE; addr < c->text_end; addr += 4) {
        uint32_t w = ram_word(c, addr);
        disassemble(w, addr, text, sizeof text);
        printf("%08x: %08x  %s\n", addr, w, text);
    }
}

/*
 * The register dump: the PC, then x0 to x31, one per line, in exactly
 * this form (the checkpoints and the course's dump checker read it):
 *   pc = 0x00010040
 *   x0 = 0x00000000
 *   ...
 *   x31 = 0x00000000
 * TODO alu: print it. For each register:
 *   printf("x%d = 0x%08x\n", i, c->x[i]);
 */
static void print_registers(const Cpu *c)
{
    (void)c;
}

/*
 * Write the screen's 4096 bytes to the file at path, exactly as they are
 * in memory: 32 x 32 little-endian 0x00RRGGBB words, row by row. Returns
 * 0, or -1 after saying why it could not.
 * TODO devices: open the file for writing as a binary file ("wb"),
 * fwrite c->screen, and check what fopen, fwrite and fclose return.
 */
static int write_screen(const Cpu *c, const char *path)
{
    (void)c;
    fprintf(stderr, "emu: cannot write %s yet: write_screen in main.c is not written\n", path);
    return -1;
}

int main(int argc, char *argv[])
{
    int disasm = 0, regs = 0;
    unsigned long max_steps = 100000000ul;
    int i = 1;

    /* The options come first: -d, -r, -n STEPS. */
    for (; i < argc && argv[i][0] == '-'; i++) {
        if (strcmp(argv[i], "-d") == 0) {
            disasm = 1;
        } else if (strcmp(argv[i], "-r") == 0) {
            regs = 1;
        } else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            max_steps = strtoul(argv[++i], NULL, 10);
        } else {
            usage();
            return 2;
        }
    }
    /* Then one to three file names. */
    int files = argc - i;
    if (files < 1 || files > 3) {
        usage();
        return 2;
    }
    const char *text_path = argv[i];
    const char *data_path = files >= 2 ? argv[i + 1] : NULL;
    const char *screen_path = files >= 3 ? argv[i + 2] : NULL;

    if (load_image(&cpu, text_path, data_path) != 0)
        return 2;
    if (disasm) {
        print_disassembly(&cpu);
        return 0;
    }

    cpu_reset(&cpu);
    run(&cpu, max_steps);

    fflush(stdout); /* the console output first, then any message */
    if (cpu.status == FAULT)
        fprintf(stderr, "emu: fault: %s\n", cpu.message);
    else if (cpu.status == HALTED || cpu.status == LIMIT)
        fprintf(stderr, "emu: stopped: %s\n", cpu.message);
    if (regs)
        print_registers(&cpu);
    if (screen_path != NULL && write_screen(&cpu, screen_path) != 0)
        return 2;

    switch (cpu.status) {
    case DONE:
        return 0;
    case EXITED:
        return (int)(cpu.exit_code & 0xff); /* the shell sees only the low 8 bits */
    default:
        return 1;
    }
}
