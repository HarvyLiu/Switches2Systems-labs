"""The checks of lab xv6-maps (course lab; the idea of printing a page table
comes from MIT 6.1810's page-table lab).

  make test-kfreecount   checkpoint 1: kfreecount() counts the free pages
  make test-vmprint      checkpoint 2: vmprint() prints init's page table
  make test-kvmranges    checkpoint 3: kvmranges() prints the kernel's
                         page table as ranges

Every check boots xv6 on one hart (CPUS=1), waits for the shell's "$ "
and reads what the kernel printed while it booted. The numbers it wants
are never typed into this file: they come from this tree, as built:
  - nm kernel/kernel gives etext, end and trampoline;
  - the C preprocessor gives PHYSTOP, PGSIZE, TRAMPOLINE, TRAPFRAME,
    KSTACK(), NPROC, USERSTACK and the PTE flags (kernel/*.h);
  - kvmmake's kvmmap() lines in kernel/vm.c give the kernel's mappings;
  - objdump -p user/_init gives init's segments.
So the expected numbers follow any change to the kernel or to init.
tests/xv6test.py runs them; see its header.
"""
import re
import subprocess

from xv6test import Xv6, ToolError, quote, report

HEADERS = ['kernel/types.h', 'kernel/param.h', 'kernel/memlayout.h', 'kernel/riscv.h']
_boot = None
_facts = None


# ------------------------------------------------------------------ the tree

def toolprefix():
    """The TOOLPREFIX xv6's Makefile picks (riscv64-unknown-elf- in the course)."""
    r = subprocess.run(['make', '--no-print-directory', '-s', '-f', 'Makefile', '-f', '-', 'xv6maps-prefix'],
                       input='xv6maps-prefix:\n\t@echo "$(TOOLPREFIX)"\n', stdout=subprocess.PIPE,
                       stderr=subprocess.DEVNULL, universal_newlines=True)
    prefix = r.stdout.strip().splitlines()[-1] if r.stdout.strip() else ''
    if not prefix:
        raise ToolError("the Makefile found no RISC-V toolchain (TOOLPREFIX)")
    return prefix


def tool(prefix, args):
    try:
        r = subprocess.run([prefix + args[0]] + args[1:], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                           universal_newlines=True)
    except OSError:
        raise ToolError('%s%s is missing' % (prefix, args[0]))
    if r.returncode != 0:
        raise ToolError('%s %s failed: %s' % (prefix + args[0], ' '.join(args[1:]), r.stderr.strip()))
    return r.stdout


def evaluate(prefix, exprs, names):
    """The values of C expressions over xv6's headers: the preprocessor
    expands the macros, Python does the arithmetic. names: symbols such as
    etext, with their values."""
    src = ''.join('#include "%s"\n' % h for h in HEADERS)
    src += ''.join('xv6maps_value %s\n' % e for e in exprs)
    r = subprocess.run([prefix + 'gcc', '-E', '-P', '-I.', '-x', 'c', '-'], input=src, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, universal_newlines=True)
    if r.returncode != 0:
        raise ToolError('%sgcc -E failed: %s' % (prefix, r.stderr.strip()))
    vals = []
    for line in r.stdout.splitlines():
        if not line.startswith('xv6maps_value '):
            continue
        e = line[len('xv6maps_value '):]
        e = re.sub(r'\(\s*(?:uint64|pte_t|int|long|unsigned long|char \*|void \*)\s*\)', '', e)
        e = re.sub(r'\b(0x[0-9a-fA-F]+|\d+)[uUlL]+\b', r'\1', e)
        vals.append(eval(e, {'__builtins__': {}}, dict(names)) & 0xffffffffffffffff)
    if len(vals) != len(exprs):
        raise ToolError('could not read the values of %s' % ', '.join(exprs))
    return vals


def facts():
    """Everything the checks expect, computed from this tree."""
    global _facts
    if _facts is not None:
        return _facts
    prefix = toolprefix()
    syms = {}
    for line in tool(prefix, ['nm', 'kernel/kernel']).splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] in ('etext', 'end', 'trampoline'):
            syms[parts[2]] = int(parts[0], 16)
    for s in ('etext', 'end', 'trampoline'):
        if s not in syms:
            raise ToolError('nm kernel/kernel has no symbol %s' % s)

    # kvmmake's kvmmap(kpgtbl, va, pa, size, perm) lines, as the source has them.
    vm = open('kernel/vm.c').read()
    body = re.search(r'\nkvmmake\(void\)\n\{(.*?)\n\}', vm, re.S)
    if not body:
        raise ToolError('kernel/vm.c has no kvmmake()')
    calls = re.findall(r'kvmmap\(\s*kpgtbl\s*,\s*(.+?)\s*,\s*(.+?)\s*,\s*(.+?)\s*,\s*([^;]+?)\s*\)\s*;',
                       body.group(1), re.S)
    stacks = 'proc_mapstacks(kpgtbl)' in body.group(1)

    names = ['PGSIZE', 'PHYSTOP', 'NPROC', 'USERSTACK', 'TRAMPOLINE', 'TRAPFRAME',
             'PTE_V', 'PTE_R', 'PTE_W', 'PTE_X', 'PTE_U']
    exprs = names + [' '.join(a.split()) for c in calls for a in c]
    base = evaluate(prefix, exprs, syms)
    v = dict(zip(names, base))
    pg = v['PGSIZE']
    flagbits = [('R', v['PTE_R']), ('W', v['PTE_W']), ('X', v['PTE_X']), ('U', v['PTE_U'])]
    v['flagbits'] = flagbits

    def fstr(perm):
        return ''.join(c if perm & b else '-' for c, b in flagbits)

    # The kernel's leaf pages: (va, pa or None for a kalloc page, flags).
    kpages = {}
    k = len(names)
    for n in range(len(calls)):
        va, pa, size, perm = base[k + 4 * n: k + 4 * n + 4]
        for off in range(0, size, pg):
            kpages[va + off] = (pa + off, fstr(perm))
    nstacks = 0
    if stacks:
        # proc_mapstacks: one kalloc page at KSTACK(p) for every slot p, R W.
        for va in evaluate(prefix, ['KSTACK(%d)' % i for i in range(v['NPROC'])], syms):
            kpages[va] = (None, fstr(v['PTE_R'] | v['PTE_W']))
        nstacks = v['NPROC']
    v['kpages'] = sorted((va, pa, f) for va, (pa, f) in kpages.items())

    # Page-table pages kvmmake allocates: the root, one per distinct
    # level-1 table and one per distinct level-0 table.
    l1 = {va >> 30 for va, _, _ in v['kpages']}
    l0 = {va >> 21 for va, _, _ in v['kpages']}
    v['kvm_used'] = 1 + len(l1) + len(l0) + nstacks
    v['kvm_tables'] = (1, len(l1), len(l0), nstacks)
    first = (syms['end'] + pg - 1) // pg * pg
    v['free_kinit'] = (v['PHYSTOP'] - first) // pg
    v['free_kvminit'] = v['free_kinit'] - v['kvm_used']
    v['ram'] = (first, v['PHYSTOP'])
    v.update(syms)

    # init's pages, as kexec makes them: each LOAD segment from the end of
    # the last one (rounded up) to vaddr + memsz, R and U plus X or W from
    # its flags; then a guard page (R W, no U) and USERSTACK stack pages.
    segs = re.findall(r'LOAD\s+off\s+\S+\s+vaddr\s+(0x[0-9a-f]+)\s+paddr\s+\S+\s+align\s+\S+\s+'
                      r'filesz\s+\S+\s+memsz\s+(0x[0-9a-f]+)\s+flags\s+(\S+)',
                      tool(prefix, ['objdump', '-p', 'user/_init']))
    if not segs:
        raise ToolError('objdump -p user/_init shows no LOAD segment')
    upages, sz = [], 0
    for vaddr, memsz, fl in segs:
        top = int(vaddr, 16) + int(memsz, 16)
        perm = v['PTE_R'] | v['PTE_U'] | (v['PTE_X'] if 'x' in fl else 0) | (v['PTE_W'] if 'w' in fl else 0)
        a = (sz + pg - 1) // pg * pg
        while a < top:
            upages.append((a, None, fstr(perm)))
            a += pg
        sz = max(sz, top)
    a = (sz + pg - 1) // pg * pg
    upages.append((a, None, fstr(v['PTE_R'] | v['PTE_W'])))
    for i in range(v['USERSTACK']):
        upages.append((a + (i + 1) * pg, None, fstr(v['PTE_R'] | v['PTE_W'] | v['PTE_U'])))
    upages.append((v['TRAPFRAME'], None, fstr(v['PTE_R'] | v['PTE_W'])))
    upages.append((v['TRAMPOLINE'], syms['trampoline'], fstr(v['PTE_R'] | v['PTE_X'])))
    v['upages'] = upages
    _facts = v
    return v


def boot():
    """One boot on one hart, shared by the checks: (lines, why or None)."""
    global _boot
    if _boot is None:
        with Xv6(cpus=1) as x:
            text = x.text()
        _boot = (text.split('\n'), x.dead)
    return _boot


def hx(n):
    return '0x%016x' % n


def line_after(lines, prefix):
    for l in lines:
        if l.startswith(prefix):
            return l
    return None


def trouble(why):
    return ' (%s)' % why if why else ''


def section(lines, start):
    """The lines after the first line that starts with start, up to the
    shell's first output."""
    for i, l in enumerate(lines):
        if l.startswith(start):
            out = []
            for m in lines[i + 1:]:
                if m.startswith('init: ') or m.startswith('$ ') or m.startswith('page table ') \
                        or m.startswith('hart '):
                    break
                out.append(m)
            return i, out
    return None, []


# ------------------------------------------------------------------ checks

def kfreecount():
    lines, why = boot()
    f = facts()
    ok = True
    for when, want in (('kinit', f['free_kinit']), ('kvminit', f['free_kvminit'])):
        w = 'free pages after %s: %d' % (when, want)
        got = line_after(lines, 'free pages after %s: ' % when)
        if got == w:
            report(True, 'kfreecount', w)
        else:
            ok = report(False, 'kfreecount', 'kernel: got %s, want %s%s'
                        % (quote(got) if got else 'no "free pages after %s" line' % when, quote(w), trouble(why)))
    return ok


def vmprint():
    lines, why = boot()
    f = facts()
    head = [i for i, l in enumerate(lines) if l.startswith('page table ')]
    if not head:
        return report(False, 'vmprint', 'kernel: got no "page table <pt>" line before init started, '
                      'want "page table 0x..." and then init\'s entries%s' % trouble(why))
    if not re.fullmatch(r'page table 0x[0-9a-f]{16}', lines[head[0]]):
        return report(False, 'vmprint', 'kernel: got %s, want "page table " and the table\'s address as %%p'
                      % quote(lines[head[0]]))
    body = []
    for l in lines[head[0] + 1:]:
        # init's own first line, or the shell's prompt, ends the table.
        if not l or l.startswith('init: ') or l.startswith('$'):
            break
        body.append(l)

    # What init's table must hold: the interior entries that lead to the
    # leaves, and the leaves, in the order a walk from index 0 meets them.
    want = []
    for va, pa, fl in f['upages']:
        want.append((1, va >> 30 << 30, None, None))
        want.append((2, va >> 21 << 21, None, None))
        want.append((3, va, pa, fl))
    want = sorted(set(want), key=lambda w: (w[1], w[0]))
    lo, hi = f['ram']
    pat = re.compile(r'((?: \.\.)*)(0x[0-9a-f]{16}): pte (0x[0-9a-f]{16}) pa (0x[0-9a-f]{16})( [R-][W-][X-][U-])?')
    bits = f['flagbits']
    for n, w in enumerate(want):
        depth, va, pa, fl = w
        shape = '%s%s: pte <pte> pa <pa>%s' % (' ..' * depth, hx(va), ' ' + fl if fl else '')
        if n >= len(body):
            return report(False, 'vmprint', 'kernel: init\'s table ended after %d lines, want a line %s%s'
                          % (len(body), quote(shape), trouble(why)))
        got = body[n]
        m = pat.fullmatch(got)
        bad = None
        if not m:
            bad = 'the line does not have the form " ..<va>: pte <pte> pa <pa>" (a leaf adds " RW-U")'
        else:
            g_depth, g_va, g_pte, g_pa = len(m.group(1)) // 3, int(m.group(2), 16), int(m.group(3), 16), \
                int(m.group(4), 16)
            g_fl = m.group(5)[1:] if m.group(5) else None
            if g_va != va:
                bad = 'a different entry'
            elif g_depth != depth:
                bad = 'an entry of this level has %d " .."' % depth
            elif not g_pte & f['PTE_V']:
                bad = 'that pte has no V bit'
            elif g_pa != (g_pte >> 10) << 12:
                bad = 'pa is not the pte\'s physical page number times 4096'
            elif (fl is None) != (g_fl is None):
                bad = 'a leaf has R W X U flags at the end, a pointer to the next level has none'
            elif fl is not None and g_fl != ''.join(c if g_pte & b else '-' for c, b in bits):
                bad = 'the flags do not match the pte\'s bits'
            elif fl is not None and g_fl != fl:
                bad = 'kexec maps this page %s' % fl
            elif pa is not None and g_pa != pa:
                bad = 'the trampoline page is at %s (nm kernel/kernel)' % hx(pa)
            elif pa is None and fl is not None and not lo <= g_pa < hi:
                bad = 'pa is not a page from kalloc'
        if bad:
            return report(False, 'vmprint', 'kernel: line %d of init\'s table: got %s, want %s (%s)'
                          % (n + 1, quote(got), quote(shape), bad))
    if len(body) > len(want):
        return report(False, 'vmprint', 'kernel: got an extra line %s after init\'s last entry'
                      % quote(body[len(want)]))
    leaves = sum(1 for w in want if w[2] is not None or w[3] is not None)
    return report(True, 'vmprint', 'init\'s table: %d lines, %d leaves, flags as kexec maps them'
                  % (len(want), leaves))


def kvmranges():
    lines, why = boot()
    f = facts()
    i, body = section(lines, 'kernel page table as ranges:')
    if i is None:
        return report(False, 'kvmranges', 'kernel: no "kernel page table as ranges:" line (main.c prints it)%s'
                      % trouble(why))
    # The expected ranges: merge pages whose va and pa follow on and whose
    # flags are the same. A kernel stack's pa comes from kalloc (unknown here).
    want = []
    for va, pa, fl in f['kpages']:
        if want:
            r = want[-1]
            if va == r[1] and fl == r[3] and pa is not None and r[2] is not None and pa == r[2] + (va - r[0]):
                r[1] = va + f['PGSIZE']
                continue
        want.append([va, va + f['PGSIZE'], pa, fl])
    pat = re.compile(r'(0x[0-9a-f]{16})-(0x[0-9a-f]{16}) ([R-][W-][X-][U-]) pa (0x[0-9a-f]{16}) pages (\d+)')
    lo, hi = f['ram']
    seen = set()
    for n, (va, end, pa, fl) in enumerate(want):
        npages = (end - va) // f['PGSIZE']
        shape = '%s-%s %s pa %s pages %d' % (hx(va), hx(end), fl, hx(pa) if pa is not None else '<pa>', npages)
        if n >= len(body):
            return report(False, 'kvmranges', 'kernel: got %d ranges, then %s, want %s%s'
                          % (n, quote(body[-1]) if body else 'nothing', quote(shape), trouble(why)))
        got = body[n]
        m = pat.fullmatch(got)
        ok = m and int(m.group(1), 16) == va and int(m.group(2), 16) == end and m.group(3) == fl \
            and int(m.group(5)) == npages
        if ok and pa is not None:
            ok = int(m.group(4), 16) == pa
        elif ok:
            g = int(m.group(4), 16)
            ok = lo <= g < hi and g not in seen
            seen.add(g)
        if not ok:
            return report(False, 'kvmranges', 'kernel: range %d: got %s, want %s' % (n + 1, quote(got), quote(shape)))
    last = '%d ranges' % len(want)
    got = body[len(want)] if len(body) > len(want) else None
    if got != last:
        return report(False, 'kvmranges', 'kernel: after the last range: got %s, want %s'
                      % (quote(got) if got is not None else 'nothing', quote(last)))
    if len(body) > len(want) + 1:
        return report(False, 'kvmranges', 'kernel: got an extra line %s after %s' % (quote(body[len(want) + 1]), quote(last)))
    return report(True, 'kvmranges', '%s, each as kvmmake and proc_mapstacks map it' % last)


CHECKPOINTS = [
    ('kfreecount', kfreecount),
    ('vmprint', vmprint),
    ('kvmranges', kvmranges),
]
