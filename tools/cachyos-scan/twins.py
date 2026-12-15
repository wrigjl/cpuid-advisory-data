#!/usr/bin/env python3
"""List the v4 twin of every znver4 package that had any hit.

usage: twins.py SNAPDIR > twins.tsv   (repo, filename, sha256 of the v4 build)
znver4 repo X-znver4 / cachyos-znver4 pairs with X-v4 / cachyos-v4.
"""
import sys, glob, os, csv
snap = sys.argv[1]
v4 = {}
for row in csv.reader(open(f'{snap}/manifest-cachyos-v4.tsv'), delimiter='\t'):
    v4[row[1]] = row
hit_names = set()
for row in csv.reader(open(f'{snap}/manifest-cachyos-znver4.tsv'), delimiter='\t'):
    repo, name, ver, fn = row[:4]
    tsv = f'{snap}/scan/{repo}/{fn.removesuffix(".pkg.tar.zst")}.tsv'
    if os.path.exists(tsv) and os.path.getsize(tsv) > 0:
        hit_names.add(name)
missing = 0
for n in sorted(hit_names):
    if n in v4:
        r = v4[n]; print(f'{r[0]}\t{r[3]}\t{r[5]}')
    else:
        missing += 1; print(f'# no v4 twin: {n}', file=sys.stderr)
print(f'{len(hit_names)} znver4 packages with hits, {missing} without a v4 twin',
      file=sys.stderr)
