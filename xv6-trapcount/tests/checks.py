"""The checks of lab xv6-trapcount (course lab).

  make test-syscall   checkpoint 1: usertrap() counts each process's system
                      calls, and a new process starts from 0
  make test-timer     checkpoint 2: timer interrupts from user space are
                      counted as timer, not as system calls; those that
                      come while the process is in the kernel are not
  make test-dev       checkpoint 3: other device interrupts from user space
                      (here the disk's) are counted as dev
  make test-badptr    checkpoint 4: badptr hands the kernel the guard page,
                      the trapframe and the kernel's first byte

Every check boots xv6 on one hart (CPUS=1), types test programs into the
shell and reads the line kexit() prints for each process:
  traps: pid <pid> <name>: syscall <n> timer <n> dev <n>
System-call counts are exact. Interrupt counts depend on timing, so a
check asks only for "at least 1" where the program makes that certain.
tests/xv6test.py runs them; see its header.
"""
import re
import subprocess

from xv6test import Xv6, ToolError, quote, report, trouble

TRAPS = re.compile(r'traps: pid (\d+) (\S+): syscall (-?\d+) timer (-?\d+) dev (-?\d+)$')


def traps(result, name):
    """The (line, syscall, timer, dev) of each traps line for name, in order."""
    out = []
    for l in result.lines:
        m = TRAPS.search(l)
        if m and m.group(2) == name:
            out.append((m.group(0), int(m.group(3)), int(m.group(4)), int(m.group(5))))
    return out


def no_line(topic, result, name):
    return report(False, topic, '%s: got no "traps: pid <pid> %s: syscall <n> timer <n> dev <n>" line, '
                  'want one when it exits (kexit() prints it)%s' % (result.cmd, name, trouble(result)))


# ------------------------------------------------------------------ checkpoint 1

# Each command and the system calls its process makes, counted from
# user/sh.c (the shell's child runs before the program does), user/echo.c
# and user/getpids.c, and confirmed by a run of the lab's solution.
SYSCALLS = [('echo hi', 'echo', 5), ('getpids 10', 'getpids', 13), ('getpids 10', 'getpids', 13),
            ('getpids', 'getpids', 4)]


def syscall():
    with Xv6(cpus=1) as x:
        runs = [(cmd, name, want, x.run(cmd)) for cmd, name, want in SYSCALLS]
    before = None
    for cmd, name, want, r in runs:
        t = traps(r, name)
        if not t:
            return no_line('syscall', r, name)
        line, got = t[0][0], t[0][1]
        if got != want:
            # With one hart, each command's process gets the proc slot the
            # last one left: counts that were never reset add up.
            if before and got == want + before[1]:
                why = ' (%d + %d: %s, the process before it in this proc slot, left its counts behind)' \
                      % (want, before[1], before[0])
            else:
                why = trouble(r)
            return report(False, 'syscall', '%s: got %s, want syscall %d%s' % (cmd, quote(line), want, why))
        before = (cmd, got)
    return report(True, 'syscall', 'echo hi made 5 system calls, getpids 10 made 13 (twice), getpids made 4')


# ------------------------------------------------------------------ checkpoint 2

def timer():
    with Xv6(cpus=1) as x:
        r = x.run('spin', timeout=120)
        b = x.run('bigalloc', timeout=120)
    if not spin(r):
        return False
    # bigalloc spends about a second in the kernel (sbrk() fills and frees
    # 64 MiB, 4 times) and almost no time in user space: the timer
    # interrupts it meets go through kernelvec and kerneltrap(), not
    # usertrap(). Measured with the solution: timer 0 in 30 runs of 30 (a
    # one-round version: timer 1 once in 40 runs); a kernel that counted
    # kerneltrap()'s interrupts too gave 9 to 13. So up to 2 passes.
    t = traps(b, 'bigalloc')
    if not t:
        return no_line('timer', b, 'bigalloc')
    line, sc, tm, _ = t[0]
    if sc != 11:
        return report(False, 'timer', 'bigalloc: got %s, want syscall 11' % quote(line))
    if tm > 2:
        return report(False, 'timer', 'bigalloc: got %s, want timer 0 (or 1 or 2, by bad luck): bigalloc '
                      'runs in the kernel, and only traps from user space count' % quote(line))
    return report(True, 'timer', 'spin made 3 system calls and took at least 1 timer interrupt; '
                  'bigalloc took at most 2')


def spin(r):
    t = traps(r, 'spin')
    if not t:
        return no_line('timer', r, 'spin')
    line, sc, tm, dv = t[0]
    if tm < 1:
        return report(False, 'timer', 'spin: got %s, want timer 1 or more (spin computes for many clock '
                      'ticks in user space)' % quote(line))
    # The same count as for getpids 0, which also calls only exit(): timer
    # interrupts must not add to it.
    if sc != 3:
        return report(False, 'timer', 'spin: got %s, want syscall 3 (spin itself calls only exit(); '
                      'a timer interrupt is not a system call)' % quote(line))
    # spin does no I/O, and with the solution its dev count is 0. A kernel
    # that also counts every timer interrupt as dev (a missing else) gives
    # it as many dev as timer traps. Up to 2 passes, for a stray console
    # interrupt.
    if dv > 2:
        return report(False, 'timer', 'spin: got %s, want dev 0 (or 1 or 2, by bad luck): spin does no I/O, '
                      'and a timer interrupt is not a device interrupt' % quote(line))
    return True


# ------------------------------------------------------------------ checkpoint 3

def dev():
    with Xv6(cpus=1) as x:
        r = x.run('diskspin', timeout=120)
    t = traps(r, 'diskspin')
    if len(t) != 2:
        if not t:
            return no_line('dev', r, 'diskspin')
        return report(False, 'dev', 'diskspin: got %d traps lines for diskspin, want 2 (the child\'s, '
                      'then the parent\'s)%s' % (len(t), trouble(r)))
    line, _, tm, dv = t[1]
    # The parent computes in user space for 5 clock ticks while the child
    # waits for the disk: the disk's interrupts come while the parent runs.
    if dv < 1:
        return report(False, 'dev', 'diskspin (the parent): got %s, want dev 1 or more (the disk '
                      'interrupted while the parent ran in user space)' % quote(line))
    if tm < 1:
        return report(False, 'dev', 'diskspin (the parent): got %s, want timer 1 or more (it computes '
                      'for 5 clock ticks)' % quote(line))
    return report(True, 'dev', 'the disk interrupted diskspin\'s parent, which never used the disk')


# ------------------------------------------------------------------ checkpoint 4

def toolprefix():
    """The TOOLPREFIX xv6's Makefile picks (riscv64-unknown-elf- in the course)."""
    r = subprocess.run(['make', '--no-print-directory', '-s', '-f', 'Makefile', '-f', '-', 'trapcount-prefix'],
                       input='trapcount-prefix:\n\t@echo "$(TOOLPREFIX)"\n', stdout=subprocess.PIPE,
                       stderr=subprocess.DEVNULL, universal_newlines=True)
    prefix = r.stdout.strip().splitlines()[-1] if r.stdout.strip() else ''
    if not prefix:
        raise ToolError('the Makefile found no RISC-V toolchain (TOOLPREFIX)')
    return prefix


def addresses():
    """badptr's addresses, from this tree: its guard page (the page after
    its last LOAD segment, as kexec() lays out a program; objdump -p), and
    TRAPFRAME and KERNBASE from kernel/memlayout.h (the C preprocessor)."""
    prefix = toolprefix()
    try:
        p = subprocess.run([prefix + 'objdump', '-p', 'user/_badptr'], stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, universal_newlines=True)
    except OSError:
        raise ToolError('%sobjdump is missing' % prefix)
    segs = re.findall(r'LOAD\s+off\s+\S+\s+vaddr\s+(0x[0-9a-f]+)\s+paddr\s+\S+\s+align\s+\S+\s+'
                      r'filesz\s+\S+\s+memsz\s+(0x[0-9a-f]+)', p.stdout)
    if not segs:
        raise ToolError('objdump -p user/_badptr shows no LOAD segment')
    pg = 4096
    top = max(int(v, 16) + int(m, 16) for v, m in segs)
    guard = (top + pg - 1) // pg * pg
    src = '#include "kernel/types.h"\n#include "kernel/riscv.h"\n#include "kernel/memlayout.h"\n' \
          'trapcount_value TRAPFRAME\ntrapcount_value KERNBASE\n'
    r = subprocess.run([prefix + 'gcc', '-E', '-P', '-I.', '-x', 'c', '-'], input=src, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, universal_newlines=True)
    vals = []
    for line in r.stdout.splitlines():
        if line.startswith('trapcount_value '):
            e = line[len('trapcount_value '):]
            e = re.sub(r'\b(0x[0-9a-fA-F]+|\d+)[uUlL]+\b', r'\1', e)
            vals.append(eval(e, {'__builtins__': {}}, {}))
    if r.returncode != 0 or len(vals) != 2:
        raise ToolError('could not read TRAPFRAME and KERNBASE from kernel/memlayout.h')
    return guard, vals[0], vals[1]


ROW = re.compile(r'badptr: (.+) 0x([0-9a-fA-F]+): (-?\d+)$')


def badptr():
    guard, trapframe, kernbase = addresses()
    with Xv6(cpus=1) as x:
        r = x.run('badptr')
    # The kernel's answers: write() copies from text (R, U: readable), so it
    # writes all 4 bytes; fstat() copies out, and text has no W, the guard
    # page no U; the trapframe has no U; nothing is mapped at KERNBASE in a
    # user page table.
    want = [('write from text', 0, 4), ('fstat into text', 0, -1), ('fstat into guard', guard, -1),
            ('write from trapframe', trapframe, -1), ('write from kernel', kernbase, -1)]
    rows = [l for l in r.lines if l.startswith('badptr: ')]
    for n, (what, addr, answer) in enumerate(want):
        shape = 'badptr: %s 0x%X: %d' % (what, addr, answer)
        if n >= len(rows):
            return report(False, 'badptr', 'badptr: got %d rows, want a row %s%s'
                          % (len(rows), quote(shape), trouble(r)))
        m = ROW.match(rows[n])
        if not m or m.group(1) != what:
            return report(False, 'badptr', 'badptr row %d: got %s, want %s' % (n + 1, quote(rows[n]), quote(shape)))
        if int(m.group(2), 16) != addr:
            return report(False, 'badptr', 'badptr row %d: got %s, want the address 0x%X'
                          % (n + 1, quote(rows[n]), addr))
        if int(m.group(3)) != answer:
            return report(False, 'badptr', 'badptr row %d: got %s, want the answer %d'
                          % (n + 1, quote(rows[n]), answer))
    if not r.ok:
        return report(False, 'badptr', 'badptr did not end at a prompt%s' % trouble(r))
    return report(True, 'badptr', 'five pointers, five answers from copyin() and copyout()')


CHECKPOINTS = [
    ('syscall', syscall),
    ('timer', timer),
    ('dev', dev),
    ('badptr', badptr),
]
