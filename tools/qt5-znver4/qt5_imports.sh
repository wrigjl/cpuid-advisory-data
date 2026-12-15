#!/bin/sh
# usage: qt5_imports.sh PKGPATH -> lines "pkg<TAB>elf<TAB>symbol" for ELFs
# importing Qt's CPU-detection symbols; "pkg<TAB>-<TAB>none" otherwise.
p=$1; b=$(basename "$p")
t=$(mktemp -d /tmp/q5i.XXXXXX); trap 'rm -rf "$t"' EXIT
tar -xf "$p" -C "$t" 2>/dev/null
hit=0
find "$t" -type f -size +1k | while read -r f; do
  head -c4 "$f" | grep -q 'ELF' || continue
  nm -D --undefined-only "$f" 2>/dev/null | grep -E '_Z18qDetectCpuFeaturesv|qt_cpu_features' \
    | awk -v b="$b" -v f="${f#$t/}" '{print b"\t"f"\t"$NF}'
done | tee "$t/out"
[ -s "$t/out" ] || printf '%s\t-\tnone\n' "$b"
