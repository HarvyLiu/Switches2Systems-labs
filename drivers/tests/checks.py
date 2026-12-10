"""The checks of lab drivers (course lab).

  make test-intrcount   checkpoint 1: devintr() counts the interrupts it
                        serves by PLIC source (irqcounts[irq], kernel/plic.c)
  make test-ctrlw       checkpoint 2: Ctrl-W in consoleintr() erases the
                        word before the cursor (and the spaces after it)

Each check boots xv6 (3 harts, as make qemu does; CPUS=1 make test for
one) and types into its shell:
  intrstat     twice. It prints how many UART and virtio interrupts reading
               README took, how many one write() of 64 bytes took, and the
               totals since boot. Disk and console counts depend on the
               buffer cache and on timing, so the checks ask for "+0",
               "+1 or more" or "about 64", never for an exact total.
  lines with Ctrl-W (the byte 0x17) in them, the first one right after
               boot. The checks compare xv6's echo and the output line.
tests/xv6test.py runs them; see its header.
"""
import re

from xv6test import Xv6, quote, report, trouble

READ = re.compile(r'intrstat: read (\d+) bytes from README: uart \+(-?\d+), virtio \+(-?\d+)$')
WROTE = re.compile(r'intrstat: wrote (\d+) bytes with one write\(\): uart \+(-?\d+), virtio \+(-?\d+)$')
TOTAL = re.compile(r'intrstat: since boot: uart (-?\d+), virtio (-?\d+), source 0 (-?\d+)$')


# ------------------------------------------------------------------ checkpoint 1

def intrstat_lines(result):
    """intrstat's three lines as (line, numbers) pairs, or a FAIL text."""
    out = []
    for pattern, shape in ((READ, 'intrstat: read <n> bytes from README: uart +<n>, virtio +<n>'),
                           (WROTE, 'intrstat: wrote <n> bytes with one write(): uart +<n>, virtio +<n>'),
                           (TOTAL, 'intrstat: since boot: uart <n>, virtio <n>, source 0 <n>')):
        found = [(l, pattern.search(l)) for l in result.lines]
        found = [(m.group(0), [int(g) for g in m.groups()]) for l, m in found if m]
        if not found:
            return 'intrstat: got no line %s%s' % (quote(shape), trouble(result))
        out.append(found[0])
    return out


def intrcount():
    with Xv6() as x:
        first = x.run('intrstat')
        second = x.run('intrstat')
    runs = []
    for r in (first, second):
        lines = intrstat_lines(r)
        if isinstance(lines, str):
            return report(False, 'intrcount', lines)
        runs.append(lines)
    (rline, (nread, ru, rv)), (wline, (nwrote, wu, wv)), (tline, (tu, tv, t0)) = runs[0]

    # Reading README right after boot needs its blocks from the disk: each
    # finished disk request is a virtio interrupt (PLIC source 1). Nothing
    # is typed or printed meanwhile, so the UART (source 10) is quiet.
    # With the lab's solution: virtio +3, uart +0 in every run.
    if rv < 1:
        return report(False, 'intrcount', 'intrstat (the first run): got %s, want virtio +1 or more (reading '
                      'README right after boot takes disk interrupts, PLIC source 1)' % quote(rline))
    if ru != 0:
        return report(False, 'intrcount', 'intrstat (the first run): got %s, want uart +0 (nothing is typed or '
                      'printed while it reads; are other sources counted as the UART\'s?)' % quote(rline))

    # uartwrite() writes one byte to THR and sleeps until the UART's
    # transmit interrupt says it may send the next: about one UART
    # interrupt per byte. With the lab's solution: uart +64 in every run.
    if not 60 <= wu <= 68 or wv != 0:
        return report(False, 'intrcount', 'intrstat (the first run): got %s, want uart +%d or close to it (one '
                      'UART interrupt per byte written), virtio +0' % (quote(wline), nwrote))

    # PLIC source 0 is no device: plic_claim() gives 0 when there is
    # nothing left to serve (another hart claimed it first). With 3 harts
    # that happens dozens of times per boot, so a kernel that counts it
    # almost always shows it here; with luck (or CPUS=1) it might not.
    for lines in runs:
        tl, (u, v, zero) = lines[2]
        if zero != 0:
            return report(False, 'intrcount', 'intrstat: got %s, want source 0 0 (a claim that gives 0 is no '
                          'interrupt: count only irq 1 and up)' % quote(tl))
    if tu < 1 or tv < 1:
        return report(False, 'intrcount', 'intrstat (the first run): got %s, want both totals above 0'
                      % quote(tline))
    tu2 = runs[1][2][1][0]
    if tu2 <= tu:
        return report(False, 'intrcount', 'intrstat (the second run): got %s, want a UART total above the '
                      'first run\'s %d (typing and printing make UART interrupts)' % (quote(runs[1][2][0]), tu))
    return report(True, 'intrcount', 'reading README took disk interrupts and no UART ones; writing %d bytes '
                  'took about one UART interrupt per byte' % nwrote)


# ------------------------------------------------------------------ checkpoint 2

BS = '\b \b'       # consputc(BACKSPACE): back, space, back

# (typed, what xv6 should echo, the output line). The first is typed right
# after boot, when the input buffer is still all zeros.
#
# cons.r, cons.w and cons.e count on past INPUT_BUF_SIZE (128); only the index
# into cons.buf wraps. The first five lines store 8 + 17 + 15 + 9 + 9 = 58
# bytes, the filler line 62 more, so "echo bye wor" is stored at 120 to 131
# and its space before "wor" at 128, which is cons.buf[0]. A Ctrl-W that reads
# cons.buf[cons.e - 1] without % INPUT_BUF_SIZE reads past the array there
# (into cons.r and cons.w, no spaces) and erases "bye wor" too: it prints
# "world", not "bye world" (code review M12 batch C, mutant no-mod).
FILLER = 'echo ' + 'a' * 56
CTRLW = [
    ('\x17echo ok', 'echo ok', 'ok'),
    ('echo hello wor\x17world', 'echo hello wor' + BS * 3 + 'world', 'hello world'),
    ('echo one two  \x17three', 'echo one two  ' + BS * 5 + 'three', 'one three'),
    ('echo a b c\x17\x17x', 'echo a b c' + BS * 1 + BS * 2 + 'x', 'a x'),
    ('echo\x17echo yes', 'echo' + BS * 4 + 'echo yes', 'yes'),
    (FILLER, FILLER, 'a' * 56),
    ('echo bye wor\x17world', 'echo bye wor' + BS * 3 + 'world', 'bye world'),
]
WRAPS = 'echo bye wor\x17world'
WRAP_HINT = (' (this line crosses byte 128 since boot: the indexes count on past INPUT_BUF_SIZE, so index '
             'cons.buf with % INPUT_BUF_SIZE, as consoleintr() does)')


def shown(typed):
    """typed as the handout writes it, with ^W for Ctrl-W."""
    return '"' + typed.replace('\x17', '^W') + '"'


def ctrlw():
    with Xv6() as x:
        runs = [(typed, echo, out, x.run(typed, timeout=10)) for typed, echo, out in CTRLW]
    for typed, echo, out, r in runs:
        got_echo = r.text.split('\n', 1)[0]
        if not r.ok:
            return report(False, 'ctrlw', 'typed %s: %s (xv6 echoed %s)' % (shown(typed), r.why, quote(got_echo[:120])))
        hint = WRAP_HINT if typed == WRAPS else ''
        if out not in r.lines:
            got = quote(r.lines[0]) if r.lines else 'nothing'
            return report(False, 'ctrlw', 'typed %s: got the output line %s, want %s%s%s'
                          % (shown(typed), got, quote(out), hint, trouble(r)))
        if got_echo != echo:
            return report(False, 'ctrlw', 'typed %s: xv6 echoed %s, want %s (each erased character is echoed '
                          'as back, space, back, as backspace does)%s' % (shown(typed), quote(got_echo), quote(echo), hint))
    return report(True, 'ctrlw', 'Ctrl-W erased words (and the spaces after them) and stopped at the start '
                  'of the line')


CHECKPOINTS = [
    ('intrcount', intrcount),
    ('ctrlw', ctrlw),
]
