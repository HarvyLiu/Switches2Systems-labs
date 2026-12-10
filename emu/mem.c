/*
 * mem.c: every memory access the emulated CPU makes. Addresses go to RAM,
 * to the screen, or to a device register; anything else is a fault, as in
 * the browser simulator.
 *
 * The machine is little-endian: the byte at the lowest address is the
 * lowest 8 bits of the value. We build values from bytes with shifts, so
 * the emulator gives the same answers on any computer, whatever its own
 * byte order.
 */
#include <stdio.h>

#include "cpu.h"
#include "decode.h"

/*
 * TODO memory: the size-byte value at p, little-endian (size is 1, 2
 * or 4): p[0] is bits 7..0, p[1] is bits 15..8, and so on.
 */
static uint32_t read_le(const uint8_t *p, uint32_t size)
{
    (void)p;
    (void)size;
    return 0;
}

/* TODO memory: store the low size bytes of v at p, little-endian. */
static void write_le(uint8_t *p, uint32_t size, uint32_t v)
{
    (void)p;
    (void)size;
    (void)v;
}

/*
 * TODO decode: the 32-bit word at addr in RAM, little-endian. The four
 * bytes are c->ram[addr] (bits 7..0) to c->ram[addr + 3] (bits 31..24).
 * Turn each byte into a uint32_t before you shift it: a uint8_t becomes an
 * int in an expression, and shifting a 1 into an int's sign bit is
 * undefined behavior.
 */
uint32_t ram_word(const Cpu *c, uint32_t addr)
{
    (void)c;
    (void)addr;
    return 0;
}

/* Fetch the instruction at the PC. Only the text holds instructions. */
int fetch(Cpu *c, uint32_t *word)
{
    uint32_t pc = c->pc;
    if (pc % 4 != 0) {
        stop(c, FAULT, "The PC is 0x%08x, which is not a multiple of 4, so no instruction can start there.", pc);
        return 0;
    }
    if (pc < TEXT_BASE || pc >= c->text_end) {
        stop(c, FAULT, "The PC jumped to 0x%08x, outside the program (0x%08x to 0x%08x).",
             pc, TEXT_BASE, c->text_end - 1);
        return 0;
    }
    *word = ram_word(c, pc);
    return 1;
}

static int outside(Cpu *c, const char *name, const char *to_from, uint32_t addr)
{
    stop(c, FAULT, "%s %s 0x%08x is outside memory. RAM is 0x00000000 to 0x0007ffff; "
         "the devices are at 0xffff0000 and 0xffff8000.", name, to_from, addr);
    return 0;
}

/*
 * Load size bytes (1, 2 or 4) from addr into *value, zero-extended.
 * name is the instruction ("lw"), for messages. Returns 1, or 0 after a
 * fault (then *value is not set).
 */
int mem_load(Cpu *c, const char *name, uint32_t addr, uint32_t size, uint32_t *value)
{
    /* TODO devices: a misaligned access (addr not a multiple of size) is a fault. */

    /* RAM. The second test keeps a read inside the ram array. */
    if (addr < RAM_SIZE && size <= RAM_SIZE - addr) {
        *value = read_le(&c->ram[addr], size);
        return 1;
    }

    /*
     * TODO devices:
     *   - the screen, SCREEN_BASE up to SCREEN_BASE + SCREEN_SIZE: read
     *     c->screen as you read RAM;
     *   - KEY_STATUS and KEY_DATA: 0 (this emulator has no keyboard);
     *   - CONSOLE_OUT can only be written: a load from it is a fault.
     * TODO exit (Part 17): EXIT can only be written: a load from any of
     * its four bytes is a fault.
     */

    return outside(c, name, "from", addr);
}

/*
 * Store the low size bytes (1, 2 or 4) of value at addr.
 * Returns 1, or 0 after a fault (then nothing was stored).
 */
int mem_store(Cpu *c, const char *name, uint32_t addr, uint32_t size, uint32_t value)
{
    /* TODO devices: a misaligned access is a fault. */

    if (addr < RAM_SIZE && size <= RAM_SIZE - addr) {
        /* TODO devices: a store into the text (TEXT_BASE up to
           c->text_end) is a fault: the text region is read-only. */
        write_le(&c->ram[addr], size, value);
        return 1;
    }

    /*
     * TODO devices:
     *   - the screen: write c->screen as you write RAM;
     *   - CONSOLE_OUT: print the lowest byte with putchar;
     *   - KEY_STATUS and KEY_DATA can only be read: a store is a fault.
     * TODO exit (Part 17): a sw to EXIT_ADDR sets c->exit_code and stops
     * the machine with stop(c, EXITED, ...); a byte or halfword store to
     * any of its four bytes is a fault.
     */

    return outside(c, name, "to", addr);
}
