#!/usr/bin/env python3
"""xv6test: the course's test driver for xv6 labs.

  make test                  every checkpoint of this lab, in order
  make test-<checkpoint>     one checkpoint
  python3 tests/xv6test.py [checkpoint ...]
  CPUS=1 make test           boot xv6 on one hart (unless a check needs a
                             number of its own)

It builds xv6, starts `make qemu` in a pseudo-terminal (as your terminal
does), waits for the shell's "$ " prompt, types the test programs' names,
waits for the next prompt, and quits QEMU with Ctrl-A x. Then it checks what
the programs printed. It prints one line per check:

  PASS  <topic>: what works
  FAIL  <topic>: got ..., want ...

and exits 1 if any check failed. Everything xv6 printed is saved in xv6.out.
Python standard library only.

For lab writers (labs/_xv6/README-for-writers.md): this file is the same in
every xv6 lab. A lab's own checks are in tests/checks.py, which this file
loads: CHECKPOINTS = [(name, function), ...], each function booting xv6
with `with Xv6(...) as x:` and reporting with expect_line() or report().
The parts:

  Xv6(cpus=None, keep_fs=False, xcflags='', gdb=False)
      One boot. cpus: the number of harts (None: $CPUS, or 3 as make qemu
      uses). keep_fs: boot with the fs.img the last boot left (else a fresh
      one), with that boot's xcflags (a BuildError otherwise). xcflags: extra compiler flags (the Makefile needs the line
      CFLAGS += $(XCFLAGS)); the kernel and user programs are rebuilt from
      clean whenever these change, and after make test. gdb: run
      `make qemu-gdb` (QEMU waits for gdb) instead of `make qemu`.
      In a with block it builds, boots, and (without gdb) waits for "$ ".
    x.run(line, timeout=20)  type line and Enter, wait for the next prompt,
                             a kernel panic or the timeout; gives a Result
                             (a prompt is "$ " ending the output, after a
                             newline or, with none, after 0.5 s of quiet; a
                             panic is "panic: " anywhere after the echo)
    x.type(text)             type text exactly (control bytes allowed:
                             "\\x10" is Ctrl-P, "\\x17" Ctrl-W, "\\x7f" Delete)
    x.expect(regex, timeout) wait for regex (str) in what xv6 prints next;
                             gives the matched text or None
    x.wait_prompt(timeout)   wait for a fresh "$ " (after gdb continues)
    x.text()                 everything this boot printed so far
    x.gdb()                  attach gdb-multiarch (Xv6(gdb=True) only):
      g.cmd(line, timeout=10)   run a gdb command, give its output or None
      g.cont()                  continue, without waiting
      g.wait_stop(timeout=20)   wait until the target stops (a breakpoint)
      g.interrupt()             stop the running target (Ctrl-C)
      g.why                     why the last cmd/wait_stop gave None
    Leaving the with block quits QEMU first (Ctrl-A x, then kill), then gdb:
    stopped at a breakpoint, that is a crash at that very instruction; a
    later Xv6(keep_fs=True) boots the disk as the crash left it.
  Result: .cmd, .text (all xv6 printed for it, the echo of the typed line
      first), .lines (the non-empty lines after the echo), .why (None, or
      why it stopped early: a panic, a timeout, an earlier failure), .ok,
      .nonl (the output did not end with a newline; FAIL lines say so)
  report(ok, topic, text)                      print one PASS or FAIL line
  expect_line(topic, result, want, passed=None)
      PASS if result has the line want; else FAIL with the program's own
      line (the one with want's "name: " prefix) and what went wrong
  expect_text(topic, got, want, passed, what)  PASS if want is in got
  usertests(topic, x, names, timeout=300)      "usertests <name>" one by one
"""
import fcntl, glob, os, pty, re, select, signal, struct, subprocess, sys, termios, threading, time

# A check that imports tests/checks.py must not leave tests/__pycache__
# behind: `make clean` has to restore exactly the starter's files.
sys.dont_write_bytecode = True

DEFAULT_CPUS = '3'          # what `make qemu` uses (Makefile: CPUS := 3)
BOOT_TIMEOUT = 30           # seconds from `make qemu` to the first prompt
RUN_TIMEOUT = 20            # seconds for one typed command
OUT_FILE = 'xv6.out'        # everything xv6 printed (make clean removes it)
FLAGS_FILE = 'xv6.flags'    # the XCFLAGS the build used (make clean removes it)

# What a prompt and a panic are. tools/docker/xv6-drive.py (the session
# recorder's driver) has the same four lines; tests/labs.test.ts checks it.
# A prompt is "$ " at a line start that ends the output; or "$ " that ends
# the output after text with no newline (a program that printed "ok" and no
# "\n" leaves "ok$ "), once the output has been quiet for PROMPT_QUIET s.
# A panic is "panic: " anywhere but in the echo of a typed line: the kernel
# prints it in the middle of a line too ("test copyout: panic: ..." in
# usertests, "$ panic: ..." at the prompt), so a program's own output must
# never contain "panic: ".
PROMPT = re.compile(rb'(?:^|[\r\n])\$ \Z')
PROMPT_NONL = re.compile(rb'\$ \Z')
PROMPT_QUIET = 0.5
PANIC = re.compile(rb'panic: [^\r\n]*')
NEVER = re.compile(rb'(?!)')

failures = 0
_boots = 0


class BuildError(Exception):
    """make failed: the message is its first error line."""


class ToolError(Exception):
    """A program the tests need is missing."""


# ------------------------------------------------------------------ reporting

def report(ok, topic, text):
    """Print one line, "PASS  topic: text" or "FAIL  topic: text"."""
    global failures
    print(('PASS  ' if ok else 'FAIL  ') + topic + ': ' + text, flush=True)
    if not ok:
        failures += 1
    return ok


def quote(s):
    """s in double quotes, with control characters shown as \\xNN."""
    return '"' + ''.join(c if c >= ' ' or c == '\t' else '\\x%02x' % ord(c) for c in s) + '"'


def trouble(result):
    """What else went wrong with a run: a kernel message about the process,
    and why it stopped early. '' if nothing, else ' (...)'."""
    notes = []
    for l in result.lines:
        if 'unknown sys call' in l or l.startswith('usertrap()'):
            notes.append('the kernel printed ' + quote(l))
            break
    if result.why:
        notes.append(result.why)
    if result.nonl:
        notes.append('the output did not end with a newline')
    return ' (' + '; '.join(notes) + ')' if notes else ''


def expect_line(topic, result, want, passed=None):
    """PASS if the program printed the line want (and the run ended at a
    prompt). Else FAIL: "<program>: got <its own line>, want <want>"."""
    name = result.cmd.split()[0] if result.cmd.split() else result.cmd
    if want in result.lines and result.ok:
        return report(True, topic, passed or want)
    if want in result.lines:
        return report(False, topic, '%s printed %s, but then %s' % (name, quote(want), result.why))
    prefix = want.split(': ', 1)[0] + ': ' if ': ' in want else None
    own = [l for l in result.lines if prefix and l.startswith(prefix)]
    if own:
        got = quote(own[0])
    elif result.lines:
        got = 'no %s line; the last line was %s' % (quote(prefix), quote(result.lines[-1])) if prefix \
            else quote(result.lines[-1])
    else:
        got = 'nothing'
    return report(False, topic, '%s: got %s, want %s%s' % (name, got, quote(want), trouble(result)))


def expect_text(topic, got, want, passed, what=None):
    """PASS if the text got contains want. what names where got came from
    (such as "print myproc()->name"); the FAIL line shows got's first line."""
    if got is not None and want in got:
        return report(True, topic, passed)
    first = [l for l in (got or '').split('\n') if l.strip()]
    shown = quote(first[0]) if first else 'nothing'
    return report(False, topic, '%sgot %s, want %s' % (what + ': ' if what else '', shown, quote(want)))


def usertests(topic, x, names, timeout=300):
    """Run "usertests <name>" for each name (one test each, so a failure
    names its test); each must print ALL TESTS PASSED."""
    ok = True
    for n in names:
        r = x.run('usertests ' + n, timeout)
        ok = expect_line('%s %s' % (topic, n), r, 'ALL TESTS PASSED', 'usertests %s passed' % n) and ok
    return ok


# ------------------------------------------------------------------ building

def _make_env():
    """The environment for the makes this driver runs: without the outer
    make's MAKEFLAGS (its -s, its variables and job server)."""
    env = dict(os.environ)
    for k in ('MAKEFLAGS', 'MFLAGS', 'MAKELEVEL', 'MAKEOVERRIDES'):
        env.pop(k, None)
    return env


def _default_cpus():
    """$CPUS (CPUS=1 make test), or CPUS=1 given to make (make test CPUS=1)."""
    if os.environ.get('CPUS'):
        return os.environ['CPUS']
    m = re.search(r'(?:^| )CPUS=(\d+)', os.environ.get('MAKEFLAGS', ''))
    return m.group(1) if m else DEFAULT_CPUS


def _read(path, default=''):
    try:
        with open(path) as f:
            return f.read().strip()
    except OSError:
        return default


def _remove_objects():
    """Delete what the compiler flags went into, so make rebuilds it."""
    for pattern in ('kernel/*.o', 'kernel/kernel', 'user/*.o', 'user/_*'):
        for f in glob.glob(pattern):
            os.remove(f)


def build(xcflags='', keep_fs=False):
    """Build kernel/kernel and fs.img with XCFLAGS=xcflags. A fresh fs.img
    unless keep_fs (and there is one). Raises BuildError."""
    want = ' '.join(xcflags.split())
    if want:
        with open('Makefile') as f:
            if '$(XCFLAGS)' not in f.read():
                raise BuildError('XCFLAGS=%s needs the line "CFLAGS += $(XCFLAGS)" in the Makefile' % want)
    if want != _read(FLAGS_FILE):
        if keep_fs and os.path.exists('fs.img'):
            # The kept disk's user programs were built with the old flags.
            raise BuildError('keep_fs=True cannot change xcflags (from "%s" to "%s"): the kept fs.img '
                             'holds programs built with the old ones' % (_read(FLAGS_FILE), want))
        _remove_objects()
    if want:
        with open(FLAGS_FILE, 'w') as f:
            f.write(want + '\n')
    elif os.path.exists(FLAGS_FILE):
        os.remove(FLAGS_FILE)
    keep = keep_fs and os.path.exists('fs.img')
    if not keep and os.path.exists('fs.img'):
        os.remove('fs.img')
    cmd = ['make', '-s'] + (['-o', 'fs.img'] if keep else []) + ['kernel/kernel', 'fs.img', 'XCFLAGS=' + want]
    r = subprocess.run(cmd, env=_make_env(), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       universal_newlines=True, timeout=900)
    if r.returncode != 0:
        lines = [l for l in r.stdout.splitlines() if l.strip()]
        errs = [l for l in lines if 'error' in l.lower()]
        raise BuildError((errs or lines or ['make exited %d' % r.returncode])[0])


def _restore_flags():
    """After make test: if the last build had extra flags, delete its
    objects, so that your next `make qemu` builds without them."""
    if os.path.exists(FLAGS_FILE):
        _remove_objects()
        os.remove(FLAGS_FILE)


# ------------------------------------------------------------------ xv6

class Result:
    """What xv6 printed for one typed line."""

    def __init__(self, cmd, text, why=None, nonl=False):
        self.cmd, self.text, self.why = cmd, text, why
        self.nonl = nonl        # its output did not end with a newline before the prompt

    @property
    def ok(self):
        return self.why is None

    @property
    def lines(self):
        # The first line is xv6's echo of what was typed.
        return [l for l in self.text.split('\n')[1:] if l.strip()]

    def __repr__(self):
        return 'Result(%r, %r, why=%r)' % (self.cmd, self.text, self.why)


class Xv6:
    """One boot of xv6 under `make qemu` (or `make qemu-gdb`)."""

    def __init__(self, cpus=None, keep_fs=False, xcflags='', gdb=False, boot_timeout=BOOT_TIMEOUT):
        self.cpus = str(cpus) if cpus is not None else _default_cpus()
        self.keep_fs, self.xcflags, self.gdb_mode = keep_fs, ' '.join(xcflags.split()), gdb
        self.boot_timeout = boot_timeout
        self.out = b''
        self.last_out = time.monotonic()    # when xv6 last printed something
        self.mark = 0          # where the output after the last prompt starts
        self.dead = None        # why no more commands can run
        self.ended = False      # QEMU has exited
        self.pid = self.fd = None
        self._gdb = None
        self.target = 'qemu-gdb' if gdb else 'qemu'

    # -- starting and stopping

    def __enter__(self):
        self.start()
        if not self.gdb_mode:
            self.wait_prompt(self.boot_timeout)
        return self

    def __exit__(self, *exc):
        self.stop()
        return False

    def start(self):
        global _boots
        build(self.xcflags, self.keep_fs)
        _boots += 1
        self.boot_no = _boots
        args = ['make', '-s', '-o', 'fs.img', self.target, 'CPUS=' + self.cpus, 'XCFLAGS=' + self.xcflags]
        self.command = ' '.join(args[:1] + args[4:6]) + (' (XCFLAGS=%s)' % self.xcflags if self.xcflags else '') \
            + (' (the disk of the last boot)' if self.keep_fs else '')
        env = _make_env()
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            try:
                os.execvpe('make', args, env)
            finally:
                os._exit(127)
        # A terminal of 80x24, as the course's recordings use.
        fcntl.ioctl(self.fd, termios.TIOCSWINSZ, struct.pack('HHHH', 24, 80, 0, 0))

    def stop(self):
        """Quit QEMU (Ctrl-A x; kill it after 5 s), then gdb; save xv6.out."""
        if self.pid is None:
            return
        if not self.ended:
            try:
                os.write(self.fd, b'\x01x')
            except OSError:
                pass
            deadline = time.monotonic() + 5
            while not self.ended and time.monotonic() < deadline:
                self.pump(0.2)
            if not self.ended:
                try:
                    os.killpg(self.pid, signal.SIGKILL)
                except OSError:
                    pass
                self.pump(0.5)
        try:
            os.waitpid(self.pid, 0)
        except ChildProcessError:
            pass
        try:
            os.close(self.fd)
        except OSError:
            pass
        if self._gdb:
            self._gdb.close()
        with open(OUT_FILE, 'a') as f:
            f.write('---- boot %d: %s\n' % (self.boot_no, self.command))
            f.write(self.text())
            if not self.text().endswith('\n'):
                f.write('\n')
        self.pid = None

    # -- reading

    def pump(self, timeout):
        """Read what xv6 printed, for up to timeout seconds (less if it
        printed something)."""
        if self.ended or self.fd is None:
            time.sleep(timeout)
            return
        try:
            r, _, _ = select.select([self.fd], [], [], timeout)
        except InterruptedError:
            return
        if r:
            try:
                data = os.read(self.fd, 4096)
            except OSError:
                data = b''
            if data:
                self.out += data
                self.last_out = time.monotonic()
            else:
                self.ended = True

    def text(self, start=0, end=None):
        return self.out[start:end].decode('utf-8', 'replace').replace('\r', '')

    def _panic_from(self, start, echo):
        """Where to look for a panic: from start; with echo (a line was
        typed at start) after the first newline, where xv6's echo of it
        ends. None while that echo has not ended yet."""
        if not echo:
            return start
        nl = self.out.find(b'\n', start)
        return None if nl < 0 else nl + 1

    def _wait(self, pattern, start, timeout, echo=False):
        """Wait for pattern (bytes regex) in the output after start; for
        PROMPT, also for PROMPT_NONL once the output has been quiet for
        PROMPT_QUIET seconds. echo: a line was typed at start (its echo is
        not a panic). Returns ('ok', match), ('panic', None), ('timeout',
        None) or ('ended', None). A panic sets self.dead."""
        deadline = time.monotonic() + timeout
        while True:
            m = pattern.search(self.out, start)
            if m:
                return 'ok', m
            if pattern is PROMPT and time.monotonic() - self.last_out >= PROMPT_QUIET:
                m = PROMPT_NONL.search(self.out, start)
                if m:
                    return 'ok', m
            at = self._panic_from(start, echo)
            p = PANIC.search(self.out, at) if at is not None else None
            if p:
                # Let the rest of the panic line (and anything after it) arrive.
                end = time.monotonic() + 1
                while time.monotonic() < end and not self.ended:
                    self.pump(0.1)
                line = PANIC.search(self.out, at).group(0).decode('utf-8', 'replace')
                self.dead = 'the kernel stopped with %s' % quote(line)
                return 'panic', None
            if self.ended:
                if not self.dead:
                    self.dead = 'QEMU ended'
                return 'ended', None
            left = deadline - time.monotonic()
            if left <= 0:
                return 'timeout', None
            self.pump(min(left, 0.2))

    def wait_prompt(self, timeout=BOOT_TIMEOUT):
        """Wait for a "$ " prompt after the last one. False if there was none."""
        if self.dead:
            return False
        what, m = self._wait(PROMPT, self.mark, timeout)
        if what == 'ok':
            self.mark = m.end()
            return True
        if what == 'timeout':
            self.dead = 'xv6 did not reach the shell prompt in %d seconds' % timeout
        return False

    def expect(self, regex, timeout=10):
        """Wait for regex (a str) in what xv6 prints after the last prompt
        (or the last expect). The matched text, or None."""
        if self.dead:
            return None
        what, m = self._wait(re.compile(regex.encode()), self.mark, timeout)
        if what != 'ok':
            return None
        self.mark = m.end()
        return m.group(0).decode('utf-8', 'replace')

    # -- typing

    def type(self, text):
        """Type text exactly, one character at a time."""
        time.sleep(0.1)
        for b in text.encode('utf-8'):
            try:
                os.write(self.fd, bytes([b]))
            except OSError:
                return
            time.sleep(0.005)
        self.pump(0)

    def run(self, line, timeout=RUN_TIMEOUT):
        """Type line and Enter at the prompt; wait for the next prompt, a
        panic, or the timeout. A panic or timeout ends this boot's runs."""
        if self.dead:
            return Result(line, '', 'not run: ' + self.dead)
        start = len(self.out)
        self.type(line + '\n')
        what, m = self._wait(PROMPT, start, timeout, echo=True)
        if what == 'ok':
            self.mark = m.end()
            if m.re is PROMPT_NONL:
                # "ok$ ": the program's last line had no newline.
                return Result(line, self.text(start, m.start()) + '\n', nonl=True)
            return Result(line, self.text(start, m.start() + 1))
        text = self.text(start)
        if what == 'timeout':
            self.dead = 'an earlier command (%s) did not finish' % line
            return Result(line, text, '%s did not finish within %d seconds' % (line.split()[0], timeout))
        return Result(line, text, self.dead)

    # -- gdb

    def gdb(self, timeout=10):
        """Attach gdb-multiarch to `make qemu-gdb` (Xv6(gdb=True))."""
        if not self.gdb_mode:
            raise ValueError('Xv6(gdb=True) is needed for gdb()')
        self._gdb = Gdb(self, timeout)
        return self._gdb


def _listening(port):
    """Is something listening on TCP port? None if this system has no
    /proc/net/tcp to tell."""
    hexport = '%04X' % port
    seen = False
    for f in ('/proc/net/tcp', '/proc/net/tcp6'):
        try:
            with open(f) as fh:
                rows = fh.read().splitlines()[1:]
        except OSError:
            continue
        seen = True
        for row in rows:
            parts = row.split()
            if len(parts) > 3 and parts[3] == '0A' and parts[1].rsplit(':', 1)[-1] == hexport:
                return True
    return False if seen else None


def _gdb_tool():
    for tool in ('gdb-multiarch', 'riscv64-unknown-elf-gdb', 'riscv64-linux-gnu-gdb'):
        for d in os.environ.get('PATH', '').split(os.pathsep):
            if os.access(os.path.join(d, tool), os.X_OK):
                return tool
    raise ToolError('no gdb-multiarch found (labs/setup/install-xv6.sh installs it)')


class Gdb:
    """gdb-multiarch attached to xv6's QEMU. Each command is followed by an
    echo of a marker, so its output ends where the marker starts."""

    def __init__(self, xv6, timeout=10):
        self.xv6 = xv6
        self.why = None
        self.n = 0
        self.pos = 0
        self.buf = b''
        self.lock = threading.Lock()
        self.eof = False
        self.pending = None
        tool = _gdb_tool()
        r = subprocess.run(['make', '-s', 'print-gdbport'], env=_make_env(), stdout=subprocess.PIPE,
                           stderr=subprocess.DEVNULL, universal_newlines=True)
        self.port = int(r.stdout.strip())
        # Wait until QEMU listens on the port (it may also end instead).
        deadline = time.monotonic() + timeout
        while True:
            up = _listening(self.port)
            if up or xv6.ended:
                break
            if up is None:
                xv6.pump(1)
                break
            if time.monotonic() > deadline:
                break
            xv6.pump(0.1)
        self.p = subprocess.Popen([tool, '-q', '-nx'], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, start_new_session=True)
        threading.Thread(target=self._reader, daemon=True).start()
        for c in ('set pagination off', 'set confirm off', 'set width 0', 'set height 0',
                  'set breakpoint pending off', 'set architecture riscv:rv64',
                  'set riscv use-compressed-breakpoints yes', 'file kernel/kernel'):
            self.cmd(c, timeout)
        self.connected = self.cmd('target remote 127.0.0.1:%d' % self.port, timeout)

    def _reader(self):
        fd = self.p.stdout.fileno()
        while True:
            try:
                data = os.read(fd, 4096)
            except OSError:
                data = b''
            if not data:
                break
            with self.lock:
                self.buf += data
        self.eof = True

    def _send(self, line):
        self.n += 1
        marker = '@@XV6TEST-%d@@' % self.n
        try:
            self.p.stdin.write(('%s\necho %s\\n\n' % (line, marker)).encode())
            self.p.stdin.flush()
        except OSError:
            pass
        return marker.encode()

    def _wait(self, marker, timeout):
        deadline = time.monotonic() + timeout
        while True:
            with self.lock:
                i = self.buf.find(marker, self.pos)
                if i >= 0:
                    text = self.buf[self.pos:i]
                    self.pos = i + len(marker)
                    out = text.decode('utf-8', 'replace').replace('(gdb) ', '').replace('\r', '')
                    self.why = None
                    return out.strip('\n')
            if self.eof:
                self.why = 'gdb ended'
                return None
            if self.xv6.dead and self.xv6.dead.startswith('the kernel stopped'):
                self.why = self.xv6.dead
                return None
            if time.monotonic() > deadline:
                self.why = 'gdb gave no answer within %d seconds' % timeout
                return None
            # Keep reading xv6's output meanwhile; a panic sets xv6.dead.
            self.xv6.pump(0.05)
            if not self.xv6.dead and PANIC.search(self.xv6.out, self.xv6.mark):
                self.xv6._wait(NEVER, self.xv6.mark, 0)

    def cmd(self, line, timeout=10):
        """Run one gdb command; its output, or None (see .why)."""
        return self._wait(self._send(line), timeout)

    def cont(self):
        """continue, without waiting for the target to stop."""
        self.pending = self._send('continue')

    def wait_stop(self, timeout=20):
        """Wait until the target stops after cont(): gdb's output (such as
        "Breakpoint 1, sys_mkdir () at kernel/sysfile.c:..."), or None."""
        marker, self.pending = self.pending, None
        if marker is None:
            raise ValueError('wait_stop() without cont()')
        return self._wait(marker, timeout)

    def interrupt(self):
        """Stop the running target, as Ctrl-C in gdb does."""
        try:
            os.kill(self.p.pid, signal.SIGINT)
        except OSError:
            pass

    def close(self):
        if self.p.poll() is None:
            self.p.kill()
        self.p.wait()


# ------------------------------------------------------------------ main

def main(argv):
    here = os.path.dirname(os.path.abspath(__file__))
    os.chdir(os.path.dirname(here))         # the lab's folder, with the Makefile
    sys.path.insert(0, here)
    sys.modules.setdefault('xv6test', sys.modules[__name__])
    import checks
    cps = list(checks.CHECKPOINTS)
    known = [n for n, _ in cps]
    names = argv or known
    for n in names:
        if n not in known:
            print('unknown checkpoint %s (this lab has: %s)' % (n, ', '.join(known)), file=sys.stderr)
            return 2
    open(OUT_FILE, 'w').close()
    try:
        for n in names:
            dict(cps)[n]()
    except BuildError as e:
        report(False, 'build', 'make failed: %s' % e)
    except ToolError as e:
        report(False, 'tools', str(e))
    finally:
        _restore_flags()
    print('(everything xv6 printed is in %s)' % OUT_FILE)
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
