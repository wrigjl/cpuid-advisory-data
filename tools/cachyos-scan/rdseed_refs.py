#!/usr/bin/env python3
"""Trace how each RDRAND/RDSEED routine in a stripped ELF is reached.

usage: objdump -d --no-show-raw-insn ELF | rdseed_refs.py
For each site: guess its routine's entry (first instruction after the
nearest preceding ret/jmp and alignment padding), then list every
instruction that references that entry (call, jmp, lea) and the bytes
back from that reference to the nearest preceding CPUID.  A routine
reached only through a 'lea' just after CPUID is the libstdc++
random_device pattern: _M_init tests CPUID once and stores a function
pointer, so the routine itself needs no check.
Also prints the routine's first 12 instructions, normalised, so copies
in different ELFs can be compared.
"""
import sys, re
ins_re = re.compile(r'^\s*([0-9a-f]+):\t(\S+)\s*(.*)$')
insns = []
for line in sys.stdin:
    m = ins_re.match(line)
    if m:
        insns.append((int(m.group(1), 16), m.group(2), m.group(3).strip()))
idx = {a: i for i, (a, _, _) in enumerate(insns)}
cpuids = [a for a, m, _ in insns if m == 'cpuid']
pad = ('nop', 'nopw', 'nopl', 'int3', 'xchg', 'cs', 'data16')
def entry(i):
    j = i
    while j > 0:
        a, m, op = insns[j - 1]
        if m.startswith(('ret', 'repz')) or m == 'jmp' or m.startswith(pad):
            k = j
            while k < len(insns) and insns[k][1].startswith(pad):
                k += 1
            return insns[k][0]
        j -= 1
    return insns[0][0]
seen = set()
for i, (a, m, op) in enumerate(insns):
    if m not in ('rdrand', 'rdseed'):
        continue
    e = entry(i)
    if e in seen:
        continue
    seen.add(e)
    tgt = f'{e:x}'
    refs = [(ra, rm) for ra, rm, rop in insns
            if re.search(rf'(^|[\s#]){tgt}(\s|$|\s<)', rop) and rm in ('call', 'jmp', 'lea')
            or (rm in ('call', 'jmp') and rop.split(' ')[0] == tgt)]
    print(f'== routine @{tgt} (site {a:x} {m} {op})')
    body = ' | '.join(f'{x[1]} {re.sub(r"0x[0-9a-f]+|[0-9a-f]{5,}", "N", x[2])}'
                      for x in insns[idx[e]:idx[e] + 12])
    print(f'   body: {body}')
    if not refs:
        print('   refs: none found (inlined or reached by computed jump)')
    for ra, rm in refs:
        prev = [c for c in cpuids if c < ra]
        d = ra - max(prev) if prev else None
        print(f'   ref {ra:x} {rm:4s} nearest-preceding-cpuid={d if d is not None else "none"} bytes')
