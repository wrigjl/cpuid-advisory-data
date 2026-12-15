#!/bin/sh
# profile_pkg.sh SNAPDIR REPO PKGNAME ELF -- gate_profile.py on one ELF
set -u
SNAP=$1 REPO=$2 NAME=$3 ELF=$4
HERE=$(cd "$(dirname "$0")" && pwd)
fn=$(awk -F'\t' -v r="$REPO" -v n="$NAME" '$1==r && $2==n {print $4}' "$SNAP"/manifest-*.tsv | head -1)
W=$(mktemp -d "${WORKDIR:-/var/tmp}/prof.XXXXXX"); trap 'rm -rf "$W"' EXIT
tar --zstd -xf "$SNAP/pkgs/$REPO/$fn" -C "$W" "$ELF" 2>/dev/null || exit 0
python3 "$HERE/gate_profile.py" "$W/$ELF" "$REPO	$NAME	$ELF"
