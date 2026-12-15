#!/bin/sh
# run_all.sh SNAPDIR -- the whole pipeline, resumable; log to SNAPDIR/run.log
set -eu
SNAP=$1
HERE=$(cd "$(dirname "$0")" && pwd)
Z="cachyos-znver4 cachyos-core-znver4 cachyos-extra-znver4"
V="cachyos-v4 cachyos-core-v4 cachyos-extra-v4"
stage() { echo "=== $(date -Is) $*" >&2; }
stage "fetch znver4";        "$HERE/fetch.sh" "$SNAP" $Z
stage "scan znver4";         "$HERE/scan_all.sh" "$SNAP" $Z
stage "v4 manifest";         "$HERE/fetch_db.sh" "$SNAP" $V
stage "fetch v4 twins";      python3 "$HERE/twins.py" "$SNAP" > "$SNAP/twins.tsv"
                             "$HERE/fetch_list.sh" "$SNAP" "$SNAP/twins.tsv"
stage "scan v4 twins";       "$HERE/scan_all.sh" "$SNAP" $V
stage "diff";                python3 "$HERE/diff.py" "$SNAP" > "$SNAP/diff.tsv"
stage "summary"
cut -f3 "$SNAP/diff.tsv" | tail -n +2 | sort | uniq -c >&2
echo "rdseed16/32 ungated in znver4: $(awk -F'\t' 'NR>1 && $6+0>0' "$SNAP/diff.tsv" | wc -l) ELFs" >&2
stage "DONE"
