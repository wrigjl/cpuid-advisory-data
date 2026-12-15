#!/bin/sh
# status.sh [SNAPDIR] -- progress of a run_all.sh run
SNAP=${1:-$HOME/cachyos-scan/snap-20261125}
echo "tmux: $(tmux has-session -t cachyos-scan 2>/dev/null && echo running || echo not running)"
grep '^===' "$SNAP/run.log" 2>/dev/null | tail -1
for r in cachyos-znver4 cachyos-core-znver4 cachyos-extra-znver4 cachyos-v4 cachyos-core-v4 cachyos-extra-v4; do
  [ -d "$SNAP/pkgs/$r" ] || [ -d "$SNAP/scan/$r" ] || continue
  printf "%-22s fetched %5s  scanned %5s  with hits %4s\n" "$r" \
    "$(ls "$SNAP/pkgs/$r" 2>/dev/null | grep -c 'zst$')" \
    "$(ls "$SNAP/scan/$r" 2>/dev/null | grep -c 'tsv$')" \
    "$(find "$SNAP/scan/$r" -name '*.tsv' -size +0 2>/dev/null | wc -l)"
done
echo "disk: $(du -sh "$SNAP" 2>/dev/null | cut -f1) used, $(df -h --output=avail "$HOME" | tail -1) free"
grep -c FETCH-FAIL "$SNAP/run.log" 2>/dev/null | sed 's/^/fetch failures: /'
