#!/usr/bin/env python3
"""Per-site guard profile of RDRAND/RDSEED in one ELF, for comparing builds.

usage: gate_profile.py ELF LABEL   -> one TSV line per site:
  LABEL  mnemonic  width  guard  routine_refs
where guard is one of
  inline   the site lies in a *guarded block* (below)
  caller   the site's routine entry is referenced (call/jmp/lea) from
           inside a guarded block
  none     neither
and routine_refs counts direct references into the routine head (from
its entry up to the site). The entry is the first non-padding
instruction after a ret/int3/ud2.

A guarded block starts where a bit test decides a branch: an
'and'/'test' with an immediate, or 'bt $n', followed by a conditional
jump. The block opens at the jump target and at the fall-through, and
runs until the next ret/jmp. Conditional jumps inside a guarded block
(within 256 bytes of its start) open further guarded blocks. That
covers the cached-flag guards (qt_cpu_features, OPENSSL_ia32cap_P,
Botan CPUID) as well as direct CPUID tests.

This is deliberately crude and over-marks guards: any flag test counts.
It is only meant for a *differential* comparison. A site that is guarded
in the v4 build and 'none' in the znver4 build is a candidate for a
compile-time-removed gate, and gets checked by hand. Backward jump
targets that were already passed aren't marked (streaming), the same
way in both builds.

Streams objdump twice (pass 1: site addresses), so memory stays small.
"""
import sys, re, subprocess, heapq

elf, label = sys.argv[1], sys.argv[2]
ins_re = re.compile(r'^\s*([0-9a-f]+):\t(\S+)\s*(.*)$')
tgt_re = re.compile(r'(?:# |^)([0-9a-f]{4,})\b')
PAD = ('nop', 'nopw', 'nopl', 'int3', 'xchg', 'cs', 'data16')


def stream():
    p = subprocess.Popen(['objdump', '-d', '--no-show-raw-insn', elf],
                         stdout=subprocess.PIPE, text=True, errors='replace')
    for line in p.stdout:
        m = ins_re.match(line)
        if m:
            yield int(m.group(1), 16), m.group(2), m.group(3).strip()
    p.wait()


def is_end(m):
    return m.startswith(('ret', 'repz')) or m == 'jmp'


def width(op):
    if re.match(r'^%r([0-9]+|[a-z][a-z])$', op):
        return 64
    if op.startswith('%e') or re.match(r'^%r[0-9]+d$', op):
        return 32
    return 16


sites = sorted(a for a, m, _ in stream() if m in ('rdrand', 'rdseed'))
if not sites:
    sys.exit()
site_set = set(sites)


def near(a):
    # binary search would be nicer; site lists are short
    return any(abs(a - s) <= 0x100 for s in sites)


lo, hi = sites[0] - 0x100, sites[-1] + 0x100
pending = []                # min-heap of future guarded-block starts
in_block = None             # start address of current guarded block
bit_test = False
fall_next = False
entry, after_boundary, prev_end = None, True, False
site_info = {}              # addr -> [mnem, width, inline?, entry]
refs = {}                   # target -> [guarded?, ...]

for a, m, op in stream():
    while pending and pending[0] < a:
        heapq.heappop(pending)
    if fall_next and not m.startswith('j'):
        in_block, fall_next = a, False
    if pending and pending[0] == a:
        heapq.heappop(pending)
        in_block = a
    is_jcc = m.startswith('j') and m != 'jmp'

    # routine entries around sites
    if lo <= a <= hi and near(a):
        if after_boundary and not m.startswith(PAD):
            entry, after_boundary = a, False
        # hard boundaries only: a routine may open with a jmp + padding
        # (Qt 5's RDSEED loop does), which looks like a function end
        if m.startswith(('ret', 'repz', 'int3', 'ud2')):
            after_boundary = True
        prev_end = is_end(m) or (prev_end and m.startswith(PAD))
    if a in site_set:
        site_info[a] = [m, width(op), in_block is not None, entry]

    # bit tests and the branches they decide
    if (m in ('and', 'test') and op.startswith('$')) or m == 'bt':
        bit_test = True
    elif is_jcc:
        t = tgt_re.findall(op)
        opened = bit_test or (in_block is not None and a - in_block <= 256)
        if opened and t:
            t = int(t[0], 16)
            if t > a:
                heapq.heappush(pending, t)
            fall_next = True
        bit_test = False
    elif not m.startswith(('mov', 'lea', 'cmp')):
        bit_test = False

    # references into the site neighbourhood
    if m in ('call', 'jmp', 'lea'):
        for t in tgt_re.findall(op):
            t = int(t, 16)
            if lo <= t <= hi and near(t):
                refs.setdefault(t, []).append(in_block is not None)
    if is_end(m):
        in_block = None

for a in sites:
    mnem, w, inline, e = site_info[a]
    r = [g for t, gs in refs.items() if e is not None and e <= t <= a for g in gs]
    guard = 'inline' if inline else ('caller' if any(r) else 'none')
    print(f'{label}\t{mnem}\t{w}\t{guard}\t{len(r)}')
