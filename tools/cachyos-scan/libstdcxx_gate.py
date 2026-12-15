#!/usr/bin/env python3
"""PASS if every RDSEED routine in an ELF is reached only behind a
CPUID.7:EBX[18] (RDSEED) test -- the libstdc++ random_device pattern.

usage: libstdcxx_gate.py ELF LABEL

Streams objdump twice (pass 1: RDSEED addresses; pass 2: the rest), so
memory stays small for 100 MB-class binaries such as cc1.

Definitions (pass 2):
- routine entry: first non-padding instruction after the nearest
  preceding ret/jmp/padding, among instructions within 0x80 bytes of an
  RDSEED. That window is the "routine cluster".
- RDSEED bit test: 'and $0x40000,...', 'test $0x40000,...' or
  'bt $0x12,...' within 12 instructions after a CPUID, then a
  conditional jump. It opens a *gated block* at the jump target
  (jne/jb family) or at the fall-through (je/jae family).
- Gating propagates: a conditional jump within 96 bytes of a gated
  block's start, before any ret/jmp, opens a gated block at its target.
  libstdc++ from GCC 15 tests the RDRAND bit inside the RDSEED block
  and branches to the 'lea'.
- A routine is gated if some 'lea' of its entry lies within 96 bytes
  after a gated-block start with no ret/jmp in between, and no call/jmp
  from outside the cluster targets it. A routine with no outside
  reference is a retry tail, reached by jumps inside the cluster.
"""
import sys, re, subprocess, collections

elf, label = sys.argv[1], sys.argv[2]
ins_re = re.compile(r'^\s*([0-9a-f]+):\t(\S+)\s*(.*)$')
tgt_re = re.compile(r'(?:# |^)([0-9a-f]{4,})\b')
PAD = ('nop', 'nopw', 'nopl', 'int3', 'xchg', 'cs', 'data16')
JCC_TAKEN = ('jne', 'jnz', 'jb', 'jc', 'jnae')       # bit set -> jump
JCC_FALL = ('je', 'jz', 'jae', 'jnb', 'jnc')         # bit set -> fall through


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


sites = [a for a, m, _ in stream() if m == 'rdseed']
if not sites:
    print(f'NONE\t{label}')
    sys.exit()
site_set = set(sites)
near = lambda a: any(abs(a - s) <= 0x80 for s in sites)
lo, hi = min(sites) - 0x80, max(sites) + 0x80

entry_of = {}
cur_entry, after_boundary = None, True
gate_starts = set()
in_gate = None            # start of the gated block we're inside, if any
since_cpuid, bit_tested, pending_fall = 99, False, False
win = collections.deque(maxlen=24)
refs = []                 # (addr, mnemonic, target, preceding insns)

for a, m, op in stream():
    in_cluster = lo <= a <= hi and near(a)
    # routine entries inside the cluster
    if in_cluster:
        if after_boundary and not m.startswith(PAD):
            cur_entry, after_boundary = a, False
        if a in site_set:
            entry_of[a] = cur_entry
        if is_end(m) or m.startswith(PAD):
            after_boundary = True

    # gated blocks
    if pending_fall and not m.startswith('j'):
        gate_starts.add(a)
        pending_fall = False
    if a in gate_starts:
        in_gate = a
    is_jcc = m.startswith('j') and m != 'jmp'
    if m == 'cpuid':
        since_cpuid, bit_tested = 0, False
    else:
        since_cpuid += 1
    if since_cpuid <= 12 and (
            (m in ('and', 'test') and op.startswith('$0x40000,'))
            or (m == 'bt' and op.startswith('$0x12,'))):
        bit_tested = True
    elif bit_tested and is_jcc:
        t = tgt_re.findall(op)
        if m in JCC_TAKEN and t:
            gate_starts.add(int(t[0], 16))
        elif m in JCC_FALL:
            pending_fall = True
        bit_tested = False
    elif is_jcc and in_gate is not None and a - in_gate <= 96:
        t = tgt_re.findall(op)
        if t:
            gate_starts.add(int(t[0], 16))
    if is_end(m):
        in_gate = None

    # references into the cluster from outside it
    if m in ('lea', 'call', 'jmp') and not in_cluster:
        for t in tgt_re.findall(op):
            t = int(t, 16)
            if lo <= t <= hi:
                refs.append((a, m, t, list(win)))
    win.append((a, m))


def lea_gated(r):
    a, _, _, prev = r
    for g in gate_starts:
        if 0 <= a - g <= 96:
            between = [x for x in prev if g <= x[0] < a]
            if not any(is_end(x[1]) for x in between):
                return True
    return False


gated = tails = unexplained = 0
for e in sorted(set(entry_of.values())):
    rs = [r for r in refs if r[2] == e]
    if not rs:
        tails += 1
    elif any(r[1] in ('call', 'jmp') for r in rs):
        unexplained += 1
    elif any(lea_gated(r) for r in rs if r[1] == 'lea'):
        gated += 1
    else:
        unexplained += 1
v = 'PASS' if unexplained == 0 and gated > 0 else 'CHECK'
print(f'{v}\t{label}\trdseed_sites={len(sites)}\tgated_routines={gated}'
      f'\ttails={tails}\tunexplained={unexplained}')
