#!/usr/bin/env python3
"""Turn pacman repo .db files into a TSV manifest.

usage: manifest.py REPO.db [REPO.db ...] > manifest.tsv
Columns: repo, name, version, filename, csize, sha256
"""
import sys, tarfile, os

for db in sys.argv[1:]:
    repo = os.path.basename(db).removesuffix('.db')
    with tarfile.open(db) as t:   # gzip or zstd handled by caller
        for m in t.getmembers():
            if not m.name.endswith('/desc'):
                continue
            f = {}
            key = None
            for line in t.extractfile(m).read().decode().splitlines():
                if line.startswith('%') and line.endswith('%'):
                    key = line.strip('%'); f[key] = []
                elif line and key:
                    f[key].append(line)
            g = lambda k: f.get(k, [''])[0]
            print('\t'.join([repo, g('NAME'), g('VERSION'), g('FILENAME'),
                             g('CSIZE'), g('SHA256SUM')]))
