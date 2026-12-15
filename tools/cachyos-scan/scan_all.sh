#!/bin/sh
# scan_all.sh SNAPDIR REPO [REPO ...]  -> SNAPDIR/scan/<repo>/*.tsv  (resumable)
set -eu
SNAP=$1; shift
HERE=$(cd "$(dirname "$0")" && pwd)
export WORKDIR="$SNAP/work"; mkdir -p "$WORKDIR"
for r in "$@"; do
  mkdir -p "$SNAP/scan/$r"
  find "$SNAP/pkgs/$r" -name '*.pkg.tar.zst' -print0 |
    xargs -0 -P 14 -I{} "$HERE/scan_pkg.sh" {} "$SNAP/scan/$r"
  echo "scanned $r: $(ls "$SNAP/scan/$r" | wc -l) pkgs, $(cat "$SNAP/scan/$r"/*.tsv | wc -l) instances" >&2
done
