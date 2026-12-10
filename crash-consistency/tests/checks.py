"""The checks of lab crash-consistency (course tests).

  make test-predict   Part A: your predictions.txt against three real
                      crashes of "mkdir d" (before-commit, after-commit,
                      mid-install)
  make test-recover   Part B: your recover_from_log on the same three
                      crashed disks: the "recovering" lines at boot, ls d,
                      and the disk after that boot, block for block (it
                      runs once predictions.txt has no ? left: its
                      messages would give Part A away)

Each crash is made by crash.py (a setup boot, then a boot under gdb that is
killed at the crash point), once per make test. These checks read fs.img
themselves, with Python's struct and the layout in kernel/fs.h, and work
out from the crashed disk what a correct recovery does: if the log header
on disk says n > 0, copy log block i+1 home to block[i] for each i < n, in
order, then write the header with n = 0. So Part A needs no Part B, and
neither part needs a disk reader of your own.
"""
import os, re, struct, sys

from xv6test import Xv6, BuildError, quote, report

sys.path.insert(0, os.getcwd())     # the lab's folder, where crash.py is
import crash                        # noqa: E402

COMMAND = 'mkdir d'
NAME = 'd'
POINTS = ['before-commit', 'after-commit', 'mid-install']
PREDICTIONS = 'predictions.txt'

BSIZE = 1024                        # kernel/fs.h
DINODE = struct.Struct('<hhhhI13I') # struct dinode: 64 bytes
DIRENT = struct.Struct('<H14s')     # struct dirent: 16 bytes
ROOTINO = 1
LOGBLOCKS = 30                      # kernel/param.h


# ------------------------------------------------------------ the disk

def superblock(img):
    """(logstart, inodestart) from the superblock in block 1."""
    magic, size, nblocks, ninodes, nlog, logstart, inodestart, bmapstart = struct.unpack_from('<8I', img, BSIZE)
    if magic != 0x10203040:
        raise ValueError('fs.img has no xv6 superblock (magic 0x%x)' % magic)
    return logstart, inodestart


def log_header(img):
    """(n, [block numbers]) of the log header on disk."""
    logstart, _ = superblock(img)
    n = struct.unpack_from('<i', img, logstart * BSIZE)[0]
    if not 0 <= n <= LOGBLOCKS:
        raise ValueError('the log header on disk says n = %d' % n)
    return n, list(struct.unpack_from('<%di' % n, img, logstart * BSIZE + 4))


def replayed(img):
    """The disk after a correct recovery: each logged block home, in
    order, then the header's n set to 0."""
    logstart, _ = superblock(img)
    n, blocks = log_header(img)
    out = bytearray(img)
    for i, b in enumerate(blocks):
        out[b * BSIZE:(b + 1) * BSIZE] = img[(logstart + 1 + i) * BSIZE:(logstart + 2 + i) * BSIZE]
    struct.pack_into('<i', out, logstart * BSIZE, 0)
    return bytes(out)


def in_root(img, name):
    """The inode number of name in the root folder, or 0."""
    _, inodestart = superblock(img)
    ino = DINODE.unpack_from(img, (inodestart + ROOTINO // 16) * BSIZE + (ROOTINO % 16) * DINODE.size)
    size, addrs = ino[4], ino[5:]
    for off in range(0, min(size, 12 * BSIZE), DIRENT.size):
        b = addrs[off // BSIZE]
        if b == 0:
            continue
        inum, raw = DIRENT.unpack_from(img, b * BSIZE + off % BSIZE)
        if inum != 0 and raw.split(b'\0', 1)[0] == name.encode():
            return inum
    return 0


def recovering_lines(img):
    """The lines a correct recovery prints for this crashed disk."""
    n, blocks = log_header(img)
    return ['recovering tail %d dst %d' % (i, b) for i, b in enumerate(blocks)]


# ------------------------------------------------------------ the crashes

_crashes = {}


def crashed(point):
    """The disk a crash of COMMAND at point leaves (bytes): made once per
    make test. Raises crash.CrashError or BuildError."""
    if point not in _crashes:
        crash.crash(crash.POINTS[point], COMMAND)
        with open('fs.img', 'rb') as f:
            _crashes[point] = f.read()
    return _crashes[point]


def crash_failed(topic, e):
    report(False, topic, 'crash.py could not crash %s: %s' % (quote(COMMAND), e))


# ------------------------------------------------------------ Part A

def read_predictions():
    """{(point, 'recovering' or 'd'): text}, or a problem (str)."""
    try:
        with open(PREDICTIONS) as f:
            text = f.read()
    except OSError:
        return '%s is missing' % PREDICTIONS
    got = {}
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith('#'):
            continue
        m = re.match(r'([\w-]+) (recovering|%s): *(.*)$' % NAME, line)
        if not m or m.group(1) not in POINTS:
            return 'line %s is not "<point> recovering: ..." or "<point> %s: ..."' % (quote(line), NAME)
        got[(m.group(1), m.group(2))] = m.group(3).strip()
    for p in POINTS:
        for what in ('recovering', NAME):
            v = got.get((p, what))
            if v is None:
                return 'no line "%s %s: ..."' % (p, what)
            if v in ('', '?'):
                return '%s %s is still "?" (replace each ? with your prediction)' % (p, what)
            if what == NAME and v.lower() not in ('yes', 'no'):
                return '%s %s: %s, want yes or no' % (p, what, quote(v))
            if what == 'recovering' and v.lower() != 'none' and not re.fullmatch(r'[\d ,]+', v):
                return '%s recovering: %s, want block numbers (such as 7 12 9) or none' % (p, quote(v))
    return got


def as_blocks(text):
    return [] if text.lower() == 'none' else [int(b) for b in re.findall(r'\d+', text)]


def show_blocks(blocks):
    return ' '.join(str(b) for b in blocks) if blocks else 'none'


def predict():
    got = read_predictions()
    if isinstance(got, str):
        report(False, 'predict', '%s: %s' % (PREDICTIONS, got))
        return
    for p in POINTS:
        topic = 'predict %s' % p
        try:
            img = crashed(p)
        except (crash.CrashError, ValueError) as e:
            crash_failed(topic, e)
            continue
        n, blocks = log_header(img)
        want_blocks = blocks if n > 0 else []
        want_d = 'yes' if in_root(replayed(img), NAME) else 'no'
        mine_blocks, mine_d = as_blocks(got[(p, 'recovering')]), got[(p, NAME)].lower()
        wrong = []
        if mine_blocks != want_blocks:
            wrong.append('got "recovering: %s", want "recovering: %s" (the log header this crash left '
                         'on disk says n = %d)' % (show_blocks(mine_blocks), show_blocks(want_blocks), n))
        if mine_d != want_d:
            wrong.append('got "%s: %s", want "%s: %s"' % (NAME, mine_d, NAME, want_d))
        if wrong:
            report(False, topic, '; '.join(wrong))
        else:
            report(True, topic, 'both predictions match this crash')


# ------------------------------------------------------------ Part B

def recover():
    # Its FAIL lines name what a correct recovery prints, which would give
    # Part A away: so it runs once every prediction is written down.
    if isinstance(read_predictions(), str):
        report(False, 'recover', 'not run yet: write your predictions in %s first (Part A), since this '
               "check's messages show what recovery prints" % PREDICTIONS)
        return
    for p in POINTS:
        topic = 'recover %s' % p
        try:
            img = crashed(p)
        except (crash.CrashError, ValueError) as e:
            crash_failed(topic, e)
            continue
        want_lines = recovering_lines(img) if log_header(img)[0] > 0 else []
        want_disk = replayed(img)
        want_d = in_root(want_disk, NAME) != 0
        with open('fs.img', 'wb') as f:
            f.write(img)
        with Xv6(keep_fs=True) as x:
            boot = x.text()
            r = x.run('ls ' + NAME)
        if x.dead and not r.text:
            report(False, topic, 'the boot after the crash did not reach the shell prompt (%s)' % x.dead)
            continue
        with open('fs.img', 'rb') as f:
            disk = f.read()
        got_lines = [l.strip() for l in boot.split('\n') if l.startswith('recovering')]
        wrong = []
        if got_lines != want_lines:
            wrong.append('the boot printed %s, want %s' % (
                ', '.join(quote(l) for l in got_lines) if got_lines else 'no "recovering" line',
                ', '.join(quote(l) for l in want_lines) if want_lines else 'no "recovering" line'))
        missing = 'ls: cannot open ' + NAME
        if not r.ok:
            wrong.append('ls %s: %s' % (NAME, r.why))
        elif want_d and missing in r.lines:
            wrong.append('ls %s: got %s, want the folder %s' % (NAME, quote(missing), NAME))
        elif not want_d and missing not in r.lines:
            wrong.append('ls %s: got %s, want %s' % (NAME, quote(r.lines[0]) if r.lines else 'nothing', quote(missing)))
        if disk != want_disk and len(disk) == len(want_disk):
            diff = [b for b in range(len(disk) // BSIZE)
                    if disk[b * BSIZE:(b + 1) * BSIZE] != want_disk[b * BSIZE:(b + 1) * BSIZE]]
            logstart, _ = superblock(img)
            names = ['%d%s' % (b, ' (the log header)' if b == logstart else '') for b in diff[:6]]
            wrong.append('after the boot, fs.img differs from the crashed disk with its log replayed '
                         'in block%s %s%s' % ('s' if len(diff) > 1 else '', ', '.join(names),
                                              ', ...' if len(diff) > 6 else ''))
        elif disk != want_disk:
            wrong.append('after the boot, fs.img has %d bytes, want %d' % (len(disk), len(want_disk)))
        # A PASS line names no block and no outcome: a page that shows the
        # solution's make test must not give Part A away.
        if wrong:
            report(False, topic, '; '.join(wrong))
        else:
            report(True, topic, 'the "recovering" lines, ls %s and the disk after the boot are what '
                   'a correct recovery gives' % NAME)


CHECKPOINTS = [
    ('predict', predict),
    ('recover', recover),
]
