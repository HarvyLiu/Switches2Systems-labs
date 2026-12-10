"""The checks of lab traps-lab-project (course lab; the ideas of a kernel
backtrace and of user-level alarms come from MIT 6.1810's traps lab).

  make test-syscall      checkpoint 1: getppid()
  make test-backtrace    checkpoint 2: backtrace() in sys_pause
  make test-alarm        checkpoint 3: sigalarm() and sigreturn()

Each checkpoint boots xv6 (CPUS=3 unless you set CPUS) and types the
course's test program for it:
  - ppidtest prints "ppidtest: ok", or one line that says what was wrong;
  - bttest calls pause(1); the kernel's backtrace() prints "backtrace:"
    and then one return address per line. The addresses change whenever
    the kernel is edited, so they are never compared: addr2line -f turns
    each into the name of its function, and the names must be sys_pause,
    syscall and usertrap, in that order;
  - alarmtest prints one line per test, "alarmtest: <test> ok" or
    "alarmtest: <test>: what went wrong".
tests/xv6test.py runs them; see its header.
"""
import re
import subprocess

from xv6test import Xv6, ToolError, expect_line, quote, report, trouble


# ------------------------------------------------------------------ 1: getppid

def syscall():
    with Xv6() as x:
        r = x.run('ppidtest')
    expect_line('syscall', r, 'ppidtest: ok', "getppid() gives the parent's pid")


# ------------------------------------------------------------------ 2: backtrace

WANT_FUNCS = ['sys_pause', 'syscall', 'usertrap']
ADDR_RE = re.compile(r'^0x[0-9a-f]{16}$')


def toolprefix():
    """The TOOLPREFIX xv6's Makefile picks (riscv64-unknown-elf- in the course)."""
    r = subprocess.run(['make', '--no-print-directory', '-s', '-f', 'Makefile', '-f', '-', 'trapslab-prefix'],
                       input='trapslab-prefix:\n\t@echo "$(TOOLPREFIX)"\n', stdout=subprocess.PIPE,
                       stderr=subprocess.DEVNULL, universal_newlines=True)
    prefix = r.stdout.strip().splitlines()[-1] if r.stdout.strip() else ''
    if not prefix:
        raise ToolError('the Makefile found no RISC-V toolchain (TOOLPREFIX)')
    return prefix


def function_names(addrs):
    """addr2line -f -e kernel/kernel: the function each address is in
    ("??" for an address in no function)."""
    tool = toolprefix() + 'addr2line'
    try:
        r = subprocess.run([tool, '-f', '-e', 'kernel/kernel'] + addrs, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, universal_newlines=True)
    except OSError:
        raise ToolError('%s is missing' % tool)
    if r.returncode != 0:
        raise ToolError('%s failed: %s' % (tool, r.stderr.strip()))
    out = r.stdout.splitlines()
    return [out[2 * i] for i in range(len(addrs))]  # name line, then file:line


def backtrace():
    with Xv6() as x:
        r = x.run('bttest')
    lines = r.lines
    if 'backtrace:' not in lines:
        report(False, 'backtrace', 'bttest: got no "backtrace:" line, want one and then %d return addresses '
               '(in %s)%s' % (len(WANT_FUNCS), ', '.join(WANT_FUNCS), trouble(r)))
        return
    addrs = []
    for l in lines[lines.index('backtrace:') + 1:]:
        if not ADDR_RE.match(l):
            break
        addrs.append(l)
    names = function_names(addrs) if addrs else []
    got = ', '.join(names) if names else 'none'
    if names == WANT_FUNCS and r.ok:
        report(True, 'backtrace', '%d return addresses, in %s' % (len(addrs), got))
        return
    report(False, 'backtrace', 'bttest: got %d return addresses (in %s), want %d (in %s)%s' %
           (len(addrs), got, len(WANT_FUNCS), ', '.join(WANT_FUNCS), trouble(r)))


# ------------------------------------------------------------------ 3: alarm

ALARM_TESTS = [
    ('handler', 'the kernel calls the handler (even at address 0)'),
    ('registers', 'sigreturn() puts back every register, a0 too'),
    ('again', 'the alarm goes off again after sigreturn()'),
    ('interval', 'sigalarm(2, ...) calls the handler about every 2 ticks'),
    ('not reentered', 'no new call while the handler runs'),
    ('off', 'sigalarm(0, 0) stops the calls'),
    ('fresh', 'a new process starts with no alarm'),
]


def alarm():
    with Xv6() as x:
        r = x.run('alarmtest', timeout=90)
    mine = [l for l in r.lines if l.startswith('alarmtest: ')]
    for name, what in ALARM_TESTS:
        topic = 'alarm ' + name
        want = 'alarmtest: %s ok' % name
        if want in mine:
            report(True, topic, what)
            continue
        own = [l for l in mine if l.startswith('alarmtest: %s: ' % name)]
        if own:
            got = quote(own[0])
        elif mine:
            got = 'no line for this test; the last line was ' + quote(mine[-1])
        else:
            got = 'no "alarmtest: " line'
        report(False, topic, 'alarmtest: got %s, want %s%s' % (got, quote(want), trouble(r)))


CHECKPOINTS = [
    ('syscall', syscall),
    ('backtrace', backtrace),
    ('alarm', alarm),
]
