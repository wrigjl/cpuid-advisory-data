#!/bin/sh
# refs_pkg.sh SNAPDIR REPO PKGNAME ELF -- run rdseed_refs.py on one ELF
set -eu
SNAP=$1 REPO=$2 NAME=$3 ELF=$4
HERE=$(cd "$(dirname "$0")" && pwd)
fn=$(awk -F'\t' -v r="$REPO" -v n="$NAME" '$1==r && $2==n {print $4}' "$SNAP"/manifest-*.tsv | head -1)
W=$(mktemp -d /var/tmp/refs.XXXXXX); trap 'rm -rf "$W"' EXIT
tar --zstd -xf "$SNAP/pkgs/$REPO/$fn" -C "$W" "$ELF"
echo "######## $NAME $ELF"
objdump -d --no-show-raw-insn "$W/$ELF" | python3 "$HERE/rdseed_refs.py"
