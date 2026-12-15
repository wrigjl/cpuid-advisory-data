# Transitive dependents of qt5-base within the three znver4 repo dbs.
# Prints: repo<TAB>filename for each dependent package.
import os, re, sys, tarfile
root = sys.argv[1]
pk = {}
for repo in ('cachyos-znver4', 'cachyos-core-znver4', 'cachyos-extra-znver4'):
    t = tarfile.open(os.path.join(root, 'db', repo))
    for m in t.getmembers():
        if not m.name.endswith('/desc'):
            continue
        txt = t.extractfile(m).read().decode()
        f = dict((m.group(1), m.group(2).split('\n'))
                 for m in re.finditer(r'%([A-Z]+)%\n(.*?)(?:\n\n|\Z)', txt, re.S))
        deps = [re.split(r'[<>=:]', x)[0] for x in f.get('DEPENDS', []) if x]
        provides = [re.split(r'[<>=:]', x)[0] for x in f.get('PROVIDES', []) if x]
        pk[f['NAME'][0]] = (repo, f['FILENAME'][0], deps, provides)
names = {'qt5-base'}
for n, (_, _, _, prov) in pk.items():
    if n == 'qt5-base':
        names |= set(prov)
changed = True
while changed:
    changed = False
    for n, (_, _, deps, prov) in pk.items():
        if n not in names and any(d in names for d in deps):
            names.add(n); names |= set(prov); changed = True
for n in sorted(names):
    if n in pk and n != 'qt5-base':
        print(pk[n][0], pk[n][1], sep='\t')
