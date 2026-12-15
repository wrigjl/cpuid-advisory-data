#!/bin/sh
# Width + gating profile of the archived Debian 13 RDRAND/RDSEED binaries
# (rdrand-replay-gap release asset, Zenodo v1.0).
set -e
D=$HOME/cachyos-scan/debian13-widths; cd "$D"
echo "2da9472ddd61af6e6985855e2ad22ea8a5a280d4cbac61339e234b02b157798a  rdrand-binaries-debian13.tar.gz" | sha256sum -c -
tar -xzf rdrand-binaries-debian13.tar.gz -C bin
find bin -type f | sort > files.txt
: > sites.tsv; : > libstdcxx.tsv
while read -r f; do
  rel=${f#bin/}
  python3 -I tools/gate_profile.py "$f" "$rel" >> sites.tsv
  if objdump -d --no-show-raw-insn "$f" | grep -qE '\srdseed\s'; then
    python3 -I tools/libstdcxx_gate.py "$f" "$rel" >> libstdcxx.tsv
  fi
  echo "done $rel"
done < files.txt
# per-ELF summary: mnemonic+width counts and guard classes
awk -F'\t' '{k=$1; c[k"\t"$2$3]++; g[k"\t"$4]++} END{for(x in c) print "count\t"x"\t"c[x]; for(x in g) print "guard\t"x"\t"g[x]}' sites.tsv | sort > summary.tsv
echo FINISHED
