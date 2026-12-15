#!/usr/bin/env python3
"""Flag ELFs whose RDRAND/RDSEED guards weaken in the znver4 build.

usage: compare_gates.py PROFILES.tsv > gates_diff.tsv
PROFILES.tsv: gate_profile.py output for both builds (repo, package,
elf, mnemonic, width, guard, refs). For each (package, elf) and each
(mnemonic, width), compares how many sites are guarded (inline or
caller) and unguarded (none) in v4 vs znver4. An ELF is flagged
'weaker' if any class has fewer guarded or more unguarded sites in
znver4; 'no-twin' if there's no v4 profile; otherwise 'same-or-stronger'.
"""
import sys, csv, collections
prof = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
for repo, pkg, elf, mnem, w, guard, refs in csv.reader(open(sys.argv[1]), delimiter='\t'):
    build = 'znver4' if 'znver4' in repo else 'v4'
    g = 'guarded' if guard in ('inline', 'caller') else 'none'
    prof[(pkg, elf)][build][(mnem, w, g)] += 1
out = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
out.writerow(['package', 'elf', 'verdict', 'classes_weaker', 'znver4', 'v4'])
fmt = lambda c: ';'.join(f'{m}{w}:{g}={n}' for (m, w, g), n in sorted(c.items()))
for (pkg, elf), b in sorted(prof.items()):
    z, v = b.get('znver4', collections.Counter()), b.get('v4')
    if not z:
        continue
    if v is None:
        out.writerow([pkg, elf, 'no-twin', '', fmt(z), '']); continue
    weaker = []
    for m, w in sorted({(m, w) for (m, w, _) in list(z) + list(v)}):
        zg, vg = z[(m, w, 'guarded')], v[(m, w, 'guarded')]
        zn, vn = z[(m, w, 'none')], v[(m, w, 'none')]
        if zg < vg or zn > vn:
            weaker.append(f'{m}{w}')
    out.writerow([pkg, elf, 'weaker' if weaker else 'same-or-stronger',
                  ','.join(weaker), fmt(z), fmt(v)])
