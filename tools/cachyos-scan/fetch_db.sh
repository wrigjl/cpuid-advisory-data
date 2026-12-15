#!/bin/sh
# fetch_db.sh SNAPDIR REPO [REPO ...]
# Download repo .db + .db.sig into SNAPDIR/db and write
# SNAPDIR/manifest-<first repo>.tsv (repo, name, version, filename, csize, sha256).
set -eu
SNAP=$1; shift
BASE=https://mirror.cachyos.org/repo/x86_64_v4
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$SNAP/db"
for r in "$@"; do
  for ext in db db.sig; do
    [ -s "$SNAP/db/$r.$ext" ] || curl -fsS --retry 5 -o "$SNAP/db/$r.$ext" "$BASE/$r/$r.$ext"
  done
  # .db may be gzip or zstd; normalise to plain tar
  [ -s "$SNAP/db/$r" ] || { zstd -dcq "$SNAP/db/$r.db" 2>/dev/null || gzip -dc "$SNAP/db/$r.db"; } > "$SNAP/db/$r"
done
MAN="$SNAP/manifest-$1.tsv"
python3 "$HERE/manifest.py" $(for r in "$@"; do echo "$SNAP/db/$r"; done) > "$MAN"
echo "$(wc -l < "$MAN") packages in $MAN" >&2
