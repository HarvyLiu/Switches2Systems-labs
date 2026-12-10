"""The checks of the xv6-boot lab (course tests, not MIT's).

  make test-stacks   checkpoint 1: each hart prints which slice of stack0
                     its sp is in, just before scheduler()
  make test-order    checkpoint 2: harts 1, 2, 3 start one at a time, in
                     ID order

Both boot xv6 with four harts (CPUS=4), whatever CPUS you give make test.
Checkpoint 2 does not trust luck: the order of "hart N starting" lines
changes from boot to boot, so the check uses gdb to hold hart 1 back and
lets hart 2 run alone. A hart 2 that does not wait for hart 1 is caught
every time.

tests/xv6test.py runs them; see its header for the parts used here.
"""
import re
import time

from xv6test import Xv6, quote, report

NHARTS = 4
SLICE = 4096                # entry.S: each hart's stack is 4096 bytes of stack0
# A line may follow the shell's "$ " prompt, or stray user bytes: the other
# harts can print after the shell has started, and user output does not take
# the kernel's print lock. So a line counts wherever it starts on its line
# (xv6.out shows the raw output).
LINE = re.compile(r'hart (\d+): sp 0x([0-9a-f]+), stack0 slice (-?\d+)$', re.M)
WANT = '"hart %d: sp 0x<address>, stack0 slice %d"'
STARTING = re.compile(r'hart (\d+) starting$', re.M)


def stack0():
    """The address of stack0, from kernel/kernel.sym (make writes it)."""
    try:
        with open('kernel/kernel.sym') as f:
            for line in f:
                parts = line.split()
                if len(parts) == 2 and parts[1] == 'stack0':
                    return int(parts[0], 16)
    except OSError:
        pass
    return None


def stacks():
    with Xv6(cpus=NHARTS) as x:
        booted = x.mark > 0
        # Harts 1-3 may print after the prompt: give them up to 5 s.
        deadline = time.monotonic() + 5
        while booted and time.monotonic() < deadline and len(set(t[0] for t in LINE.findall(x.text()))) < NHARTS:
            x.pump(0.2)
        x.pump(0.3)
        text = x.text()
    if not booted:
        report(False, 'stacks', 'xv6 did not boot to the shell prompt (%s)' % x.dead)
        return
    base = stack0()
    if base is None:
        report(False, 'stacks', 'found no stack0 in kernel/kernel.sym')
        return
    lines = {}
    for m in LINE.finditer(text):
        lines.setdefault(int(m.group(1)), []).append((int(m.group(2), 16), int(m.group(3))))
    for hart in range(NHARTS):
        got = lines.get(hart, [])
        if not got:
            report(False, 'stacks', 'hart %d printed no %s line (booted with CPUS=%d)'
                   % (hart, WANT % (hart, hart), NHARTS))
            return
        if len(got) > 1:
            report(False, 'stacks', 'hart %d printed %d "hart %d: sp ..." lines, want one' % (hart, len(got), hart))
            return
        sp, printed = got[0]
        lo, hi = base + hart * SLICE, base + (hart + 1) * SLICE
        if not lo <= sp < hi:
            report(False, 'stacks', 'hart %d: sp 0x%x is not in its slice of stack0 (0x%x to 0x%x)'
                   % (hart, sp, lo, hi))
            return
        if printed != hart:
            report(False, 'stacks', 'hart %d: got "stack0 slice %d", want "stack0 slice %d" '
                   '(sp 0x%x, stack0 at 0x%x)' % (hart, printed, hart, sp, base))
            return
    others = sorted(set(lines) - set(range(NHARTS)))
    if others:
        report(False, 'stacks', 'a "hart %d: sp ..." line, but only harts 0-%d run' % (others[0], NHARTS - 1))
        return
    report(True, 'stacks', 'harts 0-%d each print their own slice of stack0' % (NHARTS - 1))


def _in_main(bt):
    return bt is not None and re.search(r'\bmain \(\)', bt) is not None


def order():
    # 1. In gdb, with only hart 0 running (scheduler-locking on: continue
    #    runs the selected thread alone; gdb thread N is hart N-1), boot to
    #    the shell. Harts 1-3 stay at the reset address 0x1000.
    with Xv6(cpus=NHARTS, gdb=True) as x:
        g = x.gdb()
        if g.connected is None:
            report(False, 'order', 'gdb could not attach to make qemu-gdb (%s)' % g.why)
            return
        g.cmd('set scheduler-locking on')
        g.cmd('thread 1')
        g.cont()
        if not x.wait_prompt(30):
            report(False, 'order', 'with only hart 0 running, xv6 did not reach the shell prompt (%s)' % x.dead)
            return
        g.interrupt()
        g.wait_stop(10)

        # 2. Hart 1 still held back: run hart 2 alone. It must wait in
        #    main(): it may not reach kvminithart(). It is checked twice in
        #    main, so a hart that was only slow to get there is not let off.
        g.cmd('thread 3')
        g.cmd('break kvminithart thread 3')
        waits = 0
        for _ in range(5):
            g.cont()
            stop = g.wait_stop(2)
            if stop is None:
                g.interrupt()
                stop = g.cmd('bt', 10)
            if stop is not None and 'kvminithart' in stop:
                report(False, 'order', 'hart 2 went on to kvminithart() while hart 1 had not started '
                       '(gdb held hart 1 back; hart 2 must wait until started is 2)')
                return
            waits = waits + 1 if _in_main(stop) else 0
            if waits == 2:
                break
        if waits < 2:
            report(False, 'order', 'hart 2, running alone, did not get to main() and wait there')
            return
        g.cmd('delete')

        # 3. Hart 1 alone, to plicinithart(), its last setup call: it must
        #    get there, and not have let hart 2 go yet.
        g.cmd('thread 2')
        g.cmd('break plicinithart thread 2')
        g.cont()
        stop = g.wait_stop(20)
        if stop is None:
            g.interrupt()
            g.wait_stop(10)
            started = g.cmd('print started')
            report(False, 'order', 'hart 1 never reached plicinithart() (gdb: print started gave %s)'
                   % quote((started or '?').split('\n')[-1]))
            return
        started = g.cmd('print started') or ''
        if not started.endswith('= 1'):
            report(False, 'order', 'at hart 1\'s plicinithart() call, started was already %s: hart 1 let hart 2 '
                   'go before its setup was done (want 1 there)' % started.split('= ')[-1])
            return
        g.cmd('delete')

        # 4. Everyone runs: harts 1, 2 and 3 must start, in that order.
        g.cmd('set scheduler-locking off')
        g.cont()
        last = x.expect(r'hart 3 starting\r?\n', 10)
        text = x.text()
    harts = [int(h) for h in STARTING.findall(text)]
    if last is None or harts != [1, 2, 3]:
        shown = ', '.join(str(h) for h in harts) or 'none'
        report(False, 'order', 'the "hart N starting" lines came from harts: %s; want 1, 2, 3 in that order%s'
               % (shown, '' if last else ' (hart 3 never started)'))
        return
    report(True, 'order', 'with hart 1 held back, hart 2 waits; then harts 1, 2, 3 start in order')

    # 5. And with no debugger: a plain boot, in order, to the shell.
    with Xv6(cpus=NHARTS) as x:
        r = x.run('echo booted')
        text = x.text()
    harts = [int(h) for h in STARTING.findall(text)]
    report(harts == [1, 2, 3] and r.ok, 'order boot',
           'a plain boot starts harts 1, 2, 3 in order and reaches the shell' if harts == [1, 2, 3] and r.ok
           else 'the "hart N starting" lines came from harts: %s; want 1, 2, 3%s'
           % (', '.join(str(h) for h in harts) or 'none', '' if r.ok else ' (%s)' % r.why))


CHECKPOINTS = [
    ('stacks', stacks),
    ('order', order),
]
