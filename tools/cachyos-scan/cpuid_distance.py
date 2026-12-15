#!/usr/bin/env python3
"""For each RDRAND/RDSEED in an ELF, report the nearest CPUID before it.

usage: objdump -d --no-show-raw-insn ELF | cpuid_distance.py
Prints: address, instruction, bytes back to the nearest preceding CPUID
(or 'none'), and the total CPUID count.  A coarse check for stripped
binaries where function labels are meaningless.
"""
import sys, re
line_re = re.compile(r'^\s*([0-9a-f]+):\t(\S+)\s*(\S*)')
cpuids, sites = [], []
for line in sys.stdin:
    m = line_re.match(line)
    if not m: continue
    addr, mnem, op = int(m.group(1), 16), m.group(2), m.group(3)
    if mnem == 'cpuid': cpuids.append(addr)
    elif mnem in ('rdrand', 'rdseed'): sites.append((addr, f'{mnem} {op}'))
for addr, ins in sites:
    prev = [c for c in cpuids if c < addr]
    d = addr - max(prev) if prev else None
    print(f'{addr:x}\t{ins}\t{d if d is not None else "none"}\tcpuid_total={len(cpuids)}')
