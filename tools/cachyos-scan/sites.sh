#!/bin/sh
# sites.sh SNAPDIR REPO PKGNAME ELF [BEFORE] [AFTER]
# Print disassembly context around every RDRAND/RDSEED in one ELF of one
# package build, for manual gating review.
set -eu
SNAP=$1 REPO=$2 NAME=$3 ELF=$4 B=${5:-30} A=${6:-6}
fn=$(awk -F'\t' -v r="$REPO" -v n="$NAME" '$1==r && $2==n {print $4}' "$SNAP"/manifest-*.tsv | head -1)
W=$(mktemp -d /var/tmp/sites.XXXXXX); trap 'rm -rf "$W"' EXIT
tar --zstd -xf "$SNAP/pkgs/$REPO/$fn" -C "$W" "$ELF"
echo "##### $REPO $fn $ELF"
objdump -d --no-show-raw-insn -C "$W/$ELF" | awk -v B="$B" -v A="$A" '
  /^[0-9a-f]+ <.*>:$/ { fn = $0 }
  { buf[NR % (B+1)] = $0 }
  /\t(rdrand|rdseed) / { print "----- in " fn; for (i = NR-B; i <= NR; i++) if (i > 0) print buf[i % (B+1)]; after = A; next }
  after > 0 { print; after--; if (after == 0) print "" }'
