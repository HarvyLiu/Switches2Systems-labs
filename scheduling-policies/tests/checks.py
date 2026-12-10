"""The checks of lab scheduling-policies (a course lab; the idea of a
lottery scheduler for xv6 comes from the ostep-projects repository's
"xv6 lottery scheduler" project, written for x86 xv6).

  make test-tickets  checkpoint 1: settickets() and getpinfo() work, and a
                     child of fork() starts with its parent's tickets
                     (tickettest)
  make test-ticks    checkpoint 2: getpinfo() counts the timer ticks that
                     ended each process's time slices (tickstest)
  make test-lottery  checkpoint 3: on ONE hart, three computing children
                     with 30, 20 and 10 tickets share 300 ticks about
                     3 : 2 : 1 (lotterytest)
  make test-smp      checkpoint 4: the lottery kernel still works on three
                     harts (lotterytest to its end, each of its 3
                     children with a hart's worth of ticks, and some of
                     xv6's own usertests)

Checkpoints 1 and 2 boot with $CPUS harts, or 3. Checkpoint 3 always boots
with 1: with 3 harts each of the 3 children gets a hart of its own, and the
tickets do not matter. Checkpoint 4 always boots with 3.

How checkpoint 3 decides. Each tick is one draw: a child with t of the T
tickets wins it with probability p = t / T. In N draws it wins about N p of
them, give or take a standard deviation of sqrt(N p (1 - p)). The check
passes when every child's count is within 5 standard deviations of N p,
where N is the three children's ticks added up (about 300): for N = 300
that is 107-193, 60-140 and 18-82 ticks. If each tick is a fair draw, a
correct lottery falls outside these bands in fewer than 3 runs in a
million (the binomial sums, worked out for the course), so the check can fail
a correct kernel, but almost never. Round robin gives each child about
100 ticks, 5.77 and 7.75 standard deviations away for the 30- and 10-ticket
children, so it fails. The check cannot tell a lottery from any other
scheduler whose shares come out close to 3 : 2 : 1, and one run cannot
catch a bias of a few ticks.

tests/xv6test.py runs these; see its header.
"""
import math
import re

from xv6test import Xv6, expect_line, quote, report, trouble, usertests

LOTTERY_TICKS = 300
LOTTERY_TICKETS = [30, 20, 10]
LOTTERY_TIMEOUT = 120   # 300 ticks are about 30 s
SIGMAS = 5


def tickets():
    with Xv6() as x:
        r = x.run('tickettest', 30)
    ok = True
    for t in ('default', 'set', 'bad', 'inherit', 'badptr'):
        ok = expect_line('tickets', r, t + ': ok', 'tickettest ' + t + ': ok') and ok
    return ok


def ticks():
    with Xv6() as x:
        r = x.run('tickstest', 60)
    ok = True
    for t in ('spin', 'sleep', 'fresh'):
        ok = expect_line('ticks', r, t + ': ok', 'tickstest ' + t + ': ok') and ok
    return ok


CHILD = re.compile(r'^lotterytest: child (\d+) \((\d+) tickets?\) ran (-?\d+) ticks$')


def band(n, p):
    """The counts within SIGMAS standard deviations of n p: (low, high)."""
    mean = n * p
    sd = math.sqrt(n * p * (1 - p))
    return math.ceil(mean - SIGMAS * sd), math.floor(mean + SIGMAS * sd)


def lottery():
    cmd = 'lotterytest %d %s' % (LOTTERY_TICKS, ' '.join(map(str, LOTTERY_TICKETS)))
    with Xv6(cpus=1) as x:
        r = x.run(cmd, LOTTERY_TIMEOUT)
    counts = {}
    for l in r.lines:
        m = CHILD.match(l)
        if m:
            counts[int(m.group(1))] = int(m.group(3))
    if len(counts) != len(LOTTERY_TICKETS) or 'lotterytest: done' not in r.lines or not r.ok:
        own = [l for l in r.lines if l.startswith('lotterytest: ') and not CHILD.match(l)
               and not l.startswith('lotterytest: %d ticks' % LOTTERY_TICKS)]
        got = quote(own[0]) if own else (quote(r.lines[-1]) if r.lines else 'nothing')
        return report(False, 'lottery', 'lotterytest: got %s, want a "lotterytest: child 0 (30 tickets) ran ... ticks" '
                      'line per child and "lotterytest: done"%s' % (got, trouble(r)))
    total = sum(LOTTERY_TICKETS)
    n = sum(counts.values())
    if n < LOTTERY_TICKS // 2:
        return report(False, 'lottery', 'the children ran %d ticks in all during pause(%d), want about %d '
                      '(is every tick counted?)' % (n, LOTTERY_TICKS, LOTTERY_TICKS))
    ok = True
    for i, t in enumerate(LOTTERY_TICKETS):
        p = t / total
        lo, hi = band(n, p)
        c = counts[i]
        if lo <= c <= hi:
            report(True, 'lottery', 'child %d (%d of %d tickets) ran a share within %d standard deviations of %d/%d'
                   % (i, t, total, SIGMAS, t, total))
        else:
            z = (c - n * p) / math.sqrt(n * p * (1 - p))
            ok = report(False, 'lottery', 'child %d (%d of %d tickets) ran %d of %d ticks, want %d-%d '
                        '(expected %.0f; %d is %.2f standard deviations away)'
                        % (i, t, total, c, n, lo, hi, n * p, c, abs(z))) and ok
    return ok


# xv6's own tests that make many processes come and go on several harts.
USERTESTS = ['preempt', 'exitwait', 'twochildren', 'reparent2', 'killstatus', 'forkfork']


SMP_TICKS = 30


def smp():
    """On 3 harts, 3 computing children each have a hart of their own, so
    each one's time slices end on its own hart's timer, whatever its
    tickets: each must get at least a third of the 30 ticks' worth (10).
    That also catches ticks counted only on hart 0."""
    with Xv6(cpus=3) as x:
        r = x.run('lotterytest %d 3 2 1' % SMP_TICKS, 60)
        ok = expect_line('smp', r, 'lotterytest: done', 'lotterytest runs to its end on 3 harts')
        if ok:
            counts = [int(m.group(3)) for m in map(CHILD.match, r.lines) if m]
            low = [c for c in counts if c < SMP_TICKS // 3]
            if len(counts) != 3 or low:
                ok = report(False, 'smp', 'lotterytest %d 3 2 1 on 3 harts: got %s ticks for the children, '
                            'want at least %d each (each child has a hart of its own)'
                            % (SMP_TICKS, ', '.join(map(str, counts)) or 'no counts', SMP_TICKS // 3))
            else:
                ok = report(True, 'smp', 'on 3 harts each of the 3 children got at least %d ticks' % (SMP_TICKS // 3))
        return usertests('smp', x, USERTESTS, timeout=120) and ok


CHECKPOINTS = [
    ('tickets', tickets),
    ('ticks', ticks),
    ('lottery', lottery),
    ('smp', smp),
]
