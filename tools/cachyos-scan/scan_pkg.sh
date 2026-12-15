#!/bin/sh
# scan_pkg.sh PKGFILE OUTDIR
# Extract one package, prefilter ELFs by raw bytes (0F C7 with ModRM F0-FF,
# the register forms of RDRAND /6 and RDSEED /7; RDPID also matches and is
# dropped by objdump), disassemble hits, and write OUTDIR/<pkg>.tsv with one
# row per RDRAND/RDSEED instance:
#   pkgfile, elf path, function label, mnemonic, operand, width, func_has_cpuid
# Writes an empty .tsv for packages with no hits (marks it done).
set -u
PKG=$1; OUT=$2
name=$(basename "$PKG" .pkg.tar.zst)
res="$OUT/$name.tsv"
[ -e "$res" ] && exit 0
W=$(mktemp -d "${WORKDIR:-/var/tmp}/cscan.XXXXXX")
trap 'rm -rf "$W"' EXIT
tar --zstd -xf "$PKG" -C "$W" 2>/dev/null
: > "$res.part"
find "$W" -type f -size +100c | while read -r f; do
  head -c 4 "$f" 2>/dev/null | grep -q '^.ELF' || continue
  LC_ALL=C grep -qaP '\x0f\xc7[\xf0-\xff]' "$f" || continue
  rel=${f#"$W"/}
  objdump -d --no-show-raw-insn "$f" 2>/dev/null | awk -v pkg="$name" -v elf="$rel" '
    function flush() {
      for (i = 0; i < n; i++) print pkg "\t" elf "\t" fn "\t" rows[i] "\t" cpuid
      n = 0; cpuid = 0
    }
    /^[0-9a-f]+ <.*>:$/ { flush(); fn = $2; next }
    /\tcpuid/ { cpuid = 1 }
    /\t(rdrand|rdseed) / {
      split($0, a, "\t"); split(a[2], b, " "); m = b[1]; op = b[2]
      if (op ~ /^%r([0-9]+|[a-z][a-z])$/) w = 64
      else if (op ~ /^%e|^%r[0-9]+d$/) w = 32
      else w = 16
      rows[n++] = m "\t" op "\t" w
    }
    END { flush() }' >> "$res.part"
done
mv "$res.part" "$res"
