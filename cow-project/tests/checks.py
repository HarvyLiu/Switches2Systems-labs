"""The checks of lab cow-project (course lab; the idea of the lab comes
from MIT 6.1810's copy-on-write fork lab).

  make test-refcount   checkpoint 1: kalloc.c counts the references to
                       each page (kreftest, run by the kernel at boot)
  make test-share      checkpoint 2: uvmcopy() shares the parent's pages
                       copy-on-write (cowmaptest, run at boot)
  make test-fault      checkpoint 3: a write to a shared page gets its own
                       copy (cowtest's simple and three; cowlazy lazyfork,
                       nocopy and noleak)
  make test-copyout    checkpoint 4: copyout() gives a shared page its own
                       copy too (cowtest's file and forkfork; cowlazy
                       lazyread and guard)
  make test-usertests  checkpoint 5: on a copy-on-write kernel, xv6's own
                       tests of the same paths still pass

kreftest and cowmaptest are in kernel/main.c: they print one line each at
boot. cowtest.c is MIT's test program (see its header); cowlazy.c is the
course's. Checkpoints 1 and 2 share one boot, 3 and 4 another (cowlazy's
five tests one by one, then cowtest), 5 a third. A panic stops a boot, and
the commands after it are not run. Every boot uses $CPUS harts, or 3.
tests/xv6test.py runs them; see its header.
"""
from xv6test import Xv6, expect_line, quote, report, usertests

COWTEST_TIMEOUT = 180   # cowtest's forkfork alone takes about 20 s
COWLAZY_TIMEOUT = 60

_boot = None
_runs = None


def boot():
    """One boot for checkpoints 1 and 2: (lines, why or None)."""
    global _boot
    if _boot is None:
        with Xv6() as x:
            text = x.text()
        _boot = (text.split('\n'), x.dead)
    return _boot


def runs():
    """One boot for checkpoints 3 and 4: {command: Result}."""
    global _runs
    if _runs is None:
        _runs = {}
        with Xv6() as x:
            for t in ('lazyfork', 'nocopy', 'noleak', 'lazyread', 'guard'):
                _runs[t] = x.run('cowlazy ' + t, COWLAZY_TIMEOUT)
            _runs['cowtest'] = x.run('cowtest', COWTEST_TIMEOUT)
    return _runs


def bootline(topic, name):
    lines, why = boot()
    want = name + ': ok'
    got = [l for l in lines if l.startswith(name + ': ')]
    if got and got[0] == want:
        return report(True, topic, want)
    shown = quote(got[0]) if got else 'no "%s: " line' % name
    return report(False, topic, 'kernel: got %s, want %s%s'
                  % (shown, quote(want), ' (%s)' % why if why else ''))


def refcount():
    return bootline('refcount', 'kreftest')


def share():
    return bootline('share', 'cowmaptest')


def cowtest_lines(topic, wants):
    """cowtest prints its tests' lines in order: simple, simple, three,
    three, three, file, forkfork, ALL COW TESTS PASSED. Check the lines
    at these positions."""
    r = runs()['cowtest']
    ok = True
    for i, want in wants:
        got = r.lines[i] if i < len(r.lines) else None
        if got == want and (r.ok or i + 1 < len(r.lines)):
            report(True, topic, 'cowtest: %s' % want)
            continue
        if got == want:
            ok = report(False, topic, 'cowtest printed %s, but then %s' % (quote(want), r.why))
            break
        if got is None and r.lines:
            shown = 'nothing (cowtest stopped after its line %d)' % len(r.lines)
        elif got is None:
            shown = 'nothing'
        else:
            shown = quote(got)
        notes = []
        for l in r.lines:
            if l.startswith('usertrap()'):
                notes.append('the kernel printed ' + quote(l))
                break
        if r.why:
            notes.append(r.why)
        ok = report(False, topic, 'cowtest line %d: got %s, want %s%s'
                    % (i + 1, shown, quote(want), ' (%s)' % '; '.join(notes) if notes else '')) and False
        break
    return ok


def fault():
    # In the order they ran: cowlazy's tests, then cowtest.
    r = runs()
    ok = True
    for t in ('lazyfork', 'nocopy', 'noleak'):
        ok = expect_line('fault', r[t], t + ': ok', 'cowlazy ' + t + ': ok') and ok
    return cowtest_lines('fault', [(0, 'simple: ok'), (1, 'simple: ok'), (2, 'three: ok'),
                                   (3, 'three: ok'), (4, 'three: ok')]) and ok


def copyout():
    r = runs()
    ok = expect_line('copyout', r['lazyread'], 'lazyread: ok', 'cowlazy lazyread: ok')
    ok = expect_line('copyout', r['guard'], 'guard: ok', 'cowlazy guard: ok') and ok
    return cowtest_lines('copyout', [(5, 'file: ok'), (6, 'forkfork: ok'), (7, 'ALL COW TESTS PASSED')]) and ok


# xv6's own tests of what a copy-on-write fork changes: the kernel writing
# user memory (copyout, copyin), writes to read-only pages (nowrite,
# stacktest), forks in a hurry and out of memory (forkfork, sbrkfail),
# and fork and exit with lazy pages (lazy_unmap, lazy_copy). Each one also
# checks that no free page was lost.
USERTESTS = ['copyin', 'copyout', 'nowrite', 'stacktest', 'forkfork', 'sbrkfail', 'lazy_unmap', 'lazy_copy']


def usertests_cp():
    with Xv6() as x:
        r = x.run('cowlazy nocopy', COWLAZY_TIMEOUT)
        if 'nocopy: ok' not in r.lines or not r.ok:
            own = [l for l in r.lines if l.startswith('nocopy: ')]
            return report(False, 'usertests', 'not run: they check a copy-on-write kernel, and cowlazy nocopy '
                          'got %s, want "nocopy: ok" (checkpoint 3)%s'
                          % (quote(own[0]) if own else 'nothing', ' (%s)' % r.why if r.why else ''))
        return usertests('usertests', x, USERTESTS, timeout=300)


CHECKPOINTS = [
    ('refcount', refcount),
    ('share', share),
    ('fault', fault),
    ('copyout', copyout),
    ('usertests', usertests_cp),
]
