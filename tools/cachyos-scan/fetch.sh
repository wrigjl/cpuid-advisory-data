#!/bin/sh
# fetch.sh SNAPDIR REPO [REPO ...] -- dbs, manifest, and every package.
set -eu
SNAP=$1
HERE=$(cd "$(dirname "$0")" && pwd)
"$HERE/fetch_db.sh" "$@"
awk -F'\t' '{print $1"\t"$4"\t"$6}' "$SNAP/manifest-$2.tsv" > "$SNAP/list-$2.tsv"
"$HERE/fetch_list.sh" "$SNAP" "$SNAP/list-$2.tsv"
