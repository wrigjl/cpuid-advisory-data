#!/usr/bin/env python3
"""Join znver4 and v4 scan results per (package name, ELF path).

usage: diff.py SNAPDIR > SNAPDIR/diff.tsv
For each ELF, counts instances by (mnemonic, width, gated) in both builds and
labels the row:
  same            identical instance profile in both builds
  znver4-only     RDRAND/RDSEED present only in the znver4 build
  gate-lost       present in both, but some znver4 instances sit in a
                  function without CPUID where v4 had them gated
  changed         anything else
The gating flag is objdump's function-level heuristic; stripped binaries
collapse to coarse labels, so every non-"same" row needs manual review.
"""
import sys, csv, os, collections
snap = sys.argv[1]
def load(manifest):
    # znver4 and v4 builds share filenames, so key on (repo, file stem)
    prof = collections.defaultdict(collections.Counter)
    for row in csv.reader(open(manifest), delimiter='\t'):
        repo, name, fn = row[0], row[1], row[3]
        tsv = f'{snap}/scan/{repo}/{fn.removesuffix(".pkg.tar.zst")}.tsv'
        if not os.path.exists(tsv): continue
        for r in csv.reader(open(tsv), delimiter='\t'):
            _, elf, fn, m, op, w, cpu = r
            prof[(name, elf)][(m, w, 'gated' if cpu == '1' else 'ungated')] += 1
    return prof
z = load(f'{snap}/manifest-cachyos-znver4.tsv')
v = load(f'{snap}/manifest-cachyos-v4.tsv')
out = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
out.writerow(['package', 'elf', 'label', 'znver4', 'v4', 'rdseed16_32_ungated_znver4'])
fmt = lambda c: ';'.join(f'{m}{w}:{g}={n}' for (m, w, g), n in sorted(c.items()))
for key in sorted(z):
    zc, vc = z[key], v.get(key, collections.Counter())
    if zc == vc: label = 'same'
    elif not vc: label = 'znver4-only'
    elif any(g == 'ungated' and n > vc.get((m, w, g), 0) for (m, w, g), n in zc.items()):
        label = 'gate-lost'
    else: label = 'changed'
    seed = sum(n for (m, w, g), n in zc.items() if m == 'rdseed' and w in ('16', '32') and g == 'ungated')
    out.writerow([key[0], key[1], label, fmt(zc), fmt(vc), seed])
