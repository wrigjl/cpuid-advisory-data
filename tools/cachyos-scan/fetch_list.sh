#!/bin/sh
# fetch_list.sh SNAPDIR LIST
# LIST: lines of repo<TAB>filename<TAB>sha256.  Downloads into
# SNAPDIR/pkgs/<repo>/<filename>, verifies sha256, skips verified files.
set -eu
SNAP=$1; LIST=$2
export BASE=https://mirror.cachyos.org/repo/x86_64_v4 SNAP
grep -v '^#' "$LIST" | xargs -P 8 -L 1 -d '\n' sh -c '
  repo=$(printf "%s" "$0" | cut -f1); fn=$(printf "%s" "$0" | cut -f2); sum=$(printf "%s" "$0" | cut -f3)
  d="$SNAP/pkgs/$repo"; mkdir -p "$d"; f="$d/$fn"
  if [ -s "$f" ] && echo "$sum  $f" | sha256sum -c --status; then exit 0; fi
  for i in 1 2 3 4 5; do
    curl -fsS --retry 3 -o "$f.part" "$BASE/$repo/$fn" && mv "$f.part" "$f" &&
      echo "$sum  $f" | sha256sum -c --status && exit 0
    sleep 5
  done
  echo "FETCH-FAIL $repo/$fn" >&2; rm -f "$f" "$f.part"; exit 0'
echo "fetched $(grep -vc '^#' "$LIST") listed packages" >&2
