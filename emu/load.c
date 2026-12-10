/*
 * load.c: put a program image into the emulated RAM, and reset the CPU.
 *
 * An image is two raw files of bytes, exactly as they belong in memory:
 *   NAME.text.bin   the code, for address 0x00010000 (TEXT_BASE)
 *   NAME.data.bin   the data, for address 0x00020000 (DATA_BASE); may be empty
 * There is no header: the size of the text file says where the program
 * ends.
 */
#include <stdio.h>

#include "cpu.h"

/*
 * Read the whole file at path into dest, which has room for max bytes.
 * Returns how many bytes it read, or -1 (after saying why) if the file
 * cannot be read or is bigger than max.
 *
 * TODO decode: open the file as a binary file ("rb"), fread up to max
 * bytes into dest, and fclose it. Check every step that can fail:
 *   - fopen returns NULL: perror(path) says why; return -1.
 *   - more than max bytes: after reading max bytes, fgetc does not
 *     return EOF. Say so on stderr and return -1.
 */
static long read_file(const char *path, uint8_t *dest, long max)
{
    (void)dest;
    (void)max;
    fprintf(stderr, "emu: cannot read %s yet: read_file in load.c is not written\n", path);
    return -1;
}

int load_image(Cpu *c, const char *text_path, const char *data_path)
{
    long n = read_file(text_path, &c->ram[TEXT_BASE], MAX_TEXT);
    if (n < 0)
        return -1;
    if (n == 0) {
        fprintf(stderr, "emu: %s is empty, so there is no program to run\n", text_path);
        return -1;
    }
    if (n % 4 != 0) {
        fprintf(stderr, "emu: %s is %ld bytes, not a whole number of 4-byte instructions\n",
                text_path, n);
        return -1;
    }
    c->text_end = TEXT_BASE + (uint32_t)n;

    if (data_path != NULL && read_file(data_path, &c->ram[DATA_BASE], MAX_DATA) < 0)
        return -1;
    return 0;
}

/*
 * Get ready to run, as the browser does.
 *
 * TODO alu: every register 0 except sp (x2), which is STACK_TOP; the PC
 * on the first instruction (TEXT_BASE); no steps yet; the status RUNNING.
 */
void cpu_reset(Cpu *c)
{
    c->status = RUNNING;
    c->message[0] = '\0';
}
