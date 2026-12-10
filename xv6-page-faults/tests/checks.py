"""The checks of lab xv6-page-faults (course lab: count the lazy pages).

  make test-call       checkpoint 1: the lazystat() system call gives a
                       fresh process 0 0, and -1 for an address it cannot
                       write (lazytest call)
  make test-trap       checkpoint 2: the first count, lazy pages filled by
                       usertrap (lazytest trap)
  make test-copy       checkpoint 3: the second count, lazy pages filled by
                       copyin, copyout and copyinstr (lazytest copy)
  make test-lazydemo   checkpoint 4: lazydemo prints its counts, and xv6's
                       own lazy tests still pass (usertests lazy_alloc,
                       lazy_unmap, lazy_copy, lazy_copyinstr, lazy_sbrk)

Each checkpoint boots xv6 once (with $CPUS harts, or 3 as make qemu uses)
and types the programs. user/lazytest.c says what each part checks.
tests/xv6test.py runs them; see its header.
"""
import re

from xv6test import Xv6, expect_line, quote, report, trouble, usertests


def part(name):
    with Xv6() as x:
        r = x.run('lazytest ' + name)
    what = {
        'call': 'lazystat() gives a fresh process 0 0 and returns -1 for a bad address',
        'trap': 'the first count is the lazy pages usertrap filled, for this process only',
        'copy': 'the second count is the lazy pages copyin, copyout and copyinstr filled',
    }[name]
    return expect_line(name, r, 'lazytest: %s ok' % name, what)


def call():
    return part('call')


def trap():
    return part('trap')


def copy():
    return part('copy')


# What lazydemo prints, line by line (the kernel's "sepc=" lines left out);
# a regex where a line holds an address or a pid.
DEMO = [
    re.compile(r'sbrk: 1 page at 0x[0-9a-f]{16}, store reads back y'),
    '  [after sbrk: 0 filled by usertrap, 0 filled by copyin/copyout]',
    re.compile(r'sbrklazy: 6 pages at 0x[0-9a-f]{16}'),
    '  [after sbrklazy: 0 filled by usertrap, 0 filled by copyin/copyout]',
    'load from page 0 reads 0',
    '  [after the load: 1 filled by usertrap, 0 filled by copyin/copyout]',
    'store to page 1, reads back x',
    '  [after the store: 2 filled by usertrap, 0 filled by copyin/copyout]',
    'read() into pages 2-3 returned 200',
    '  [after read(): 2 filled by usertrap, 2 filled by copyin/copyout]',
    re.compile(r'usertrap\(\): unexpected scause 0xc pid=\d+'),
    'jump into page 4: child exit status -1',
    re.compile(r'usertrap\(\): unexpected scause 0xf pid=\d+'),
    'store just past sz: child exit status -1',
]


def matches(want, line):
    if isinstance(want, str):
        return line == want
    return want.fullmatch(line) is not None


def lazydemo():
    with Xv6() as x:
        r = x.run('lazydemo')
        lines = [l for l in r.lines if not l.strip().startswith('sepc=')]
        ok = True
        n = 0
        if r.ok and not any(l.startswith('  [') for l in lines):
            ok = report(False, 'lazydemo', 'lazydemo printed no counts (it prints them once kernel/syscall.h '
                        'has SYS_lazystat)')
        for w in (DEMO if ok else []):
            if n < len(lines) and matches(w, lines[n]):
                n += 1
                continue
            shown = w if isinstance(w, str) else w.pattern
            got = quote(lines[n]) if n < len(lines) else 'nothing more'
            ok = report(False, 'lazydemo', 'lazydemo: line %d: got %s, want %s%s'
                        % (n + 1, got, quote(shown), '' if r.ok else trouble(r)))
            break
        if ok:
            ok = report(r.ok, 'lazydemo', 'lazydemo prints the right two counts after each step'
                        if r.ok else 'lazydemo%s' % trouble(r))
        ut = usertests('usertests', x, ['lazy_alloc', 'lazy_unmap', 'lazy_copy', 'lazy_copyinstr',
                                        'lazy_sbrk'], timeout=120)
    return ok and ut


CHECKPOINTS = [
    ('call', call),
    ('trap', trap),
    ('copy', copy),
    ('lazydemo', lazydemo),
]
