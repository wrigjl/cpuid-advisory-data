#!/bin/sh
# regate_all.sh SNAPDIR -- gate profiles for every ELF in diff.tsv, both
# builds, then compare_gates.py. Resumable (per-ELF result files).
set -eu
SNAP=$1
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=$SNAP/regate; mkdir -p "$OUT/parts"
export WORKDIR=$SNAP/work
# job list: repo<TAB>package<TAB>elf for znver4 and its v4 twin
awk -F'\t' 'NR>1 {print $1"\t"$2}' "$SNAP/diff.tsv" | sort -u > "$OUT/elfs.tsv"
awk -F'\t' -v snap="$SNAP" '
  FILENAME ~ /znver4/ { z[$2] = $1; next }
  FILENAME ~ /-v4/    { v[$2] = $1; next }
  { if ($1 in z) print z[$1]"\t"$1"\t"$2; if ($1 in v) print v[$1]"\t"$1"\t"$2 }
' "$SNAP/manifest-cachyos-znver4.tsv" "$SNAP/manifest-cachyos-v4.tsv" "$OUT/elfs.tsv" > "$OUT/jobs.tsv"
echo "$(wc -l < "$OUT/jobs.tsv") jobs" >&2
n=0
while IFS="$(printf '\t')" read -r repo pkg elf; do
  n=$((n+1)); printf '%s\t%s\t%s\t%s\n' "$n" "$repo" "$pkg" "$elf"
done < "$OUT/jobs.tsv" | xargs -P 6 -d '\n' -n 1 sh -c '
  n=$(printf "%s" "$0" | cut -f1); repo=$(printf "%s" "$0" | cut -f2)
  pkg=$(printf "%s" "$0" | cut -f3); elf=$(printf "%s" "$0" | cut -f4)
  part="'"$OUT"'/parts/$n.tsv"; [ -e "$part" ] && exit 0
  "'"$HERE"'/profile_pkg.sh" "'"$SNAP"'" "$repo" "$pkg" "$elf" > "$part.tmp" && mv "$part.tmp" "$part"'
cat "$OUT"/parts/*.tsv > "$OUT/profiles.tsv"
python3 "$HERE/compare_gates.py" "$OUT/profiles.tsv" > "$OUT/gates_diff.tsv"
cut -f3 "$OUT/gates_diff.tsv" | tail -n +2 | sort | uniq -c >&2
echo "=== $(date -Is) REGATE DONE" >&2
