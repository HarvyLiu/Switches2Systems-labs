"""The checks of lab sleep-wakeup (course lab): kernel semaphores.

  make test-count   checkpoint 1: semdown() takes one without waiting while
                    the value is above 0, and semup() adds one
  make test-sleep   checkpoint 2: a waiter sleeps (SLEEPING, not RUNNABLE),
                    and one semup() lets exactly one of two waiters through
  make test-kill    checkpoint 3: kill() gets a waiter out of semdown()
  make test-race    checkpoint 4: two processes hand a turn back and forth
                    200 times, with the kernel built with -DWIDEN_SLEEP_RACE

Each check boots xv6 and types "semtest <checkpoint>" (user/semtest.c),
which prints "semtest: <checkpoint> ok" or what went wrong. test-race
boots on 3 harts whatever CPUS says; its kernel's test hook
(widen_sleep_race() in kernel/proc.c) spins at the start of sleep_prepare()
in semtest's processes, so that a wakeup that comes between releasing the
condition lock and sleep_prepare() is lost every time, not once in a while.
tests/xv6test.py runs them; see its header.
"""
from xv6test import Xv6, expect_line


def count():
    with Xv6() as x:
        r = x.run('semtest count', timeout=30)
    expect_line('count', r, 'semtest: count ok',
                'semdown() passes while the value is above 0, and semup() adds one')


def sleep():
    with Xv6() as x:
        r = x.run('semtest sleep', timeout=40)
    expect_line('sleep', r, 'semtest: sleep ok',
                'a waiter sleeps, and one semup() lets one of two waiters through')


def kill():
    with Xv6() as x:
        r = x.run('semtest kill', timeout=30)
    expect_line('kill', r, 'semtest: kill ok', 'a killed process leaves semdown()')


def race():
    with Xv6(cpus=3, xcflags='-DWIDEN_SLEEP_RACE') as x:
        r = x.run('semtest race', timeout=90)
    expect_line('race', r, 'semtest: race ok',
                '200 rounds of semup()/semdown() with the race window widened')


CHECKPOINTS = [
    ('count', count),
    ('sleep', sleep),
    ('kill', kill),
    ('race', race),
]
