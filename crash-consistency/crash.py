#!/usr/bin/env python3
"""crash.py: crash xv6 at one of this lab's crash points (a course tool).

  python3 crash.py <point> '<xv6 command>' [--first '<command>' ...] [--skip N]

  <point>    before-commit, after-commit or mid-install (or 1, 2, 3): the
             crashpoint(1), (2) and (3) calls the lab added to kernel/log.c
  --first C  type C in the setup boot, before the crash boot (repeat it
             for more commands): files and folders the command needs
  --skip N   let the first N stops at that point go on: crash in a later
             commit of the same command instead of its first

What it does, step by step:
  1. builds xv6 and a fresh fs.img, boots it once on one hart (init
     creates /console then, so the crash boot commits nothing before its
     prompt), types the --first commands, and quits;
  2. runs make qemu-gdb CPUS=1 on that disk, waits until QEMU listens on
     its gdb port, attaches gdb-multiarch and sets
         break crashpoint if where == N
  3. continues, waits for xv6's prompt and types the command;
  4. when gdb stops there, prints the process, log.lh.n and the block
     numbers log.lh.block[0] .. log.lh.block[n-1];
  5. kills QEMU with SIGKILL, sent to the make qemu-gdb process group this
     tool started (never to QEMU by name): a crash at that instruction.
Every block xv6 wrote before the stop is in fs.img (a disk write in xv6
waits until QEMU has it), and nothing after it is. Boot that disk with
make qemu to see what recovery finds. Everything xv6 printed is in xv6.out.

It needs no other tool of yours: only make, QEMU and gdb-multiarch, as
make qemu-gdb does. tests/checks.py uses it for make test.
"""
import os, re, signal, sys, time

sys.dont_write_bytecode = True      # leave no __pycache__ in the lab
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'tests'))
import xv6test                      # noqa: E402  (the course's test driver)

POINTS = {'before-commit': 1, 'after-commit': 2, 'mid-install': 3}
NAMES = {n: name for name, n in POINTS.items()}
WHAT = {1: 'before the commit: the log is written, its header is not',
        2: 'after the commit: the header is written, nothing installed yet',
        3: 'in the middle of the install: the first block is home'}
STOP_TIMEOUT = 30       # seconds for the command to reach the crash point


class CrashError(Exception):
    """The crash did not happen as asked: the message says why."""


class Crash:
    """What one crash run saw."""

    def __init__(self, point, command):
        self.point, self.command = point, command
        self.process = None     # the process that was committing
        self.n = None           # log.lh.n at the stop
        self.blocks = []        # log.lh.block[0 .. n-1] at the stop


def point_number(text):
    """1, 2 or 3 from a name or a number; CrashError otherwise."""
    if text in POINTS:
        return POINTS[text]
    if text in ('1', '2', '3'):
        return int(text)
    raise CrashError('unknown crash point %s (use before-commit, after-commit or mid-install)'
                     % xv6test.quote(text))


def _gdb_value(out, what):
    """The value gdb printed for "print ..." ("$1 = 3" gives "3")."""
    m = re.search(r'\$\d+ = (.*)', out or '')
    if not m:
        raise CrashError('gdb did not print %s (it said %s)' % (what, xv6test.quote((out or '').strip())))
    return m.group(1).strip()


def crash(point, command, first=(), skip=0, say=None):
    """Crash xv6 at crashpoint(point) while it runs command. Leaves the
    crashed disk in fs.img and gives a Crash. say(line) is called for each
    step (None: quiet). Raises CrashError, xv6test.BuildError or
    xv6test.ToolError."""
    say = say or (lambda line: None)
    c = Crash(point, command)

    # 1. A fresh disk, booted once: init creates /console; --first commands.
    say('a fresh fs.img, booted once (init creates console)')
    with xv6test.Xv6(cpus=1) as x:
        if x.dead:
            raise CrashError('the setup boot did not reach the shell prompt (%s)' % x.dead)
        for f in first:
            say('typed in the setup boot: %s' % f)
            r = x.run(f)
            if not r.ok:
                raise CrashError('%s in the setup boot: %s' % (xv6test.quote(f), r.why))

    # 2. The crash boot, under gdb, on that disk.
    with xv6test.Xv6(cpus=1, keep_fs=True, gdb=True) as x:
        g = x.gdb()
        if not g.connected or 'Remote debugging' not in g.connected:
            raise CrashError('gdb could not attach to QEMU (%s)' % (g.why or (g.connected or '').strip()))
        out = g.cmd('break crashpoint if where == %d' % point)
        if not out or 'Breakpoint 1 at' not in out:
            raise CrashError('gdb could not set the breakpoint: %s' % xv6test.quote((out or g.why or '').strip()))
        if skip:
            g.cmd('ignore 1 %d' % skip)
        say('make qemu-gdb CPUS=1; gdb: break crashpoint if where == %d%s'
            % (point, ' (and ignore its first %d stops)' % skip if skip else ''))
        g.cont()
        if not x.wait_prompt():
            raise CrashError('xv6 did not reach the shell prompt under gdb (%s)' % x.dead)

        # 3. Type the command; wait for the stop (or the command's end).
        start = len(x.out)
        x.type(command + '\n')
        say('typed: %s' % command)
        marker, g.pending = g.pending, None
        deadline = time.monotonic() + STOP_TIMEOUT
        stop = None
        while stop is None:
            stop = g._wait(marker, 0.5)
            if stop is not None:
                break
            if g.why and not g.why.startswith('gdb gave no answer'):
                raise CrashError('gdb stopped working: %s' % g.why)
            if xv6test.PROMPT.search(x.out, start):
                raise CrashError('xv6 finished %s without reaching crashpoint(%d): '
                                 'no commit reached that point (did the command write anything?)'
                                 % (xv6test.quote(command), point))
            if time.monotonic() > deadline:
                raise CrashError('%s did not reach crashpoint(%d) within %d seconds'
                                 % (xv6test.quote(command), point, STOP_TIMEOUT))
        if 'crashpoint' not in stop:
            raise CrashError('gdb stopped somewhere else: %s' % xv6test.quote(stop.strip()))

        # 4. What the log holds in memory at the stop.
        name = (g.cmd('printf "%s\\n", myproc()->name') or '').strip()
        if not name:
            raise CrashError('gdb did not print myproc()->name (%s)' % (g.why or 'no output'))
        c.process = name
        c.n = int(_gdb_value(g.cmd('print log.lh.n'), 'log.lh.n'))
        if c.n > 0:
            blocks = _gdb_value(g.cmd('print log.lh.block[0]@log.lh.n'), 'log.lh.block')
            c.blocks = [int(b) for b in re.findall(r'\d+', blocks)]
        say('stopped at crashpoint(%d), %s, in process %s' % (point, WHAT[point], c.process))

        # 5. The crash: SIGKILL to the process group of the make qemu-gdb
        # that Xv6 started (its own pid), never a kill by name.
        try:
            os.killpg(x.pid, signal.SIGKILL)
        except OSError:
            pass
        deadline = time.monotonic() + 5
        while not x.ended and time.monotonic() < deadline:
            x.pump(0.2)
    return c


def main(argv):
    os.chdir(HERE)
    args, first, skip = [], [], 0
    i = 0
    try:
        while i < len(argv):
            a = argv[i]
            if a in ('--first', '--skip'):
                if i + 1 >= len(argv):
                    raise CrashError('%s needs a value' % a)
                if a == '--first':
                    first.append(argv[i + 1])
                else:
                    if not argv[i + 1].isdigit():
                        raise CrashError('--skip needs a number, not %s' % xv6test.quote(argv[i + 1]))
                    skip = int(argv[i + 1])
                i += 2
            elif a in ('-h', '--help'):
                print(__doc__.split('\n\n')[0].strip())
                return 0
            else:
                args.append(a)
                i += 1
        if len(args) != 2:
            raise CrashError("usage: python3 crash.py <point> '<xv6 command>' [--first '<command>' ...] [--skip N]")
        point = point_number(args[0])
        open(xv6test.OUT_FILE, 'w').close()
        c = crash(point, args[1], first, skip, say=lambda line: print('crash: ' + line, flush=True))
    except (CrashError, xv6test.BuildError, xv6test.ToolError) as e:
        print('crash: ' + str(e), file=sys.stderr)
        return 1
    finally:
        xv6test._restore_flags()
    print('crash: log.lh.n = %d' % c.n)
    print('crash: log.lh.block = {%s}' % ', '.join(str(b) for b in c.blocks))
    print('crash: QEMU killed; fs.img is the disk as this crash left it')
    print('crash: boot it with make qemu to see what recovery finds')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
