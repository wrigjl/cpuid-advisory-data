Debian 13: operand widths and gating of RDRAND/RDSEED sites, 2026-11-26

Input: the 20 archived Debian 13 RDRAND/RDSEED binaries from the published
artifact (../rdrand-replay-gap/release-assets/rdrand-binaries-debian13.tar.gz,
Zenodo v1.0), sha256
2da9472ddd61af6e6985855e2ad22ea8a5a280d4cbac61339e234b02b157798a (matches
its MANIFEST.txt; re-checked by the script). Using the archive rather than a
fresh debian:13 container keeps the files identical to the ones the
published prevalence counts describe.

Run on kiriko with tools/debian13-widths/run.sh, which calls
tools/cachyos-scan/gate_profile.py on every file and
tools/cachyos-scan/libstdcxx_gate.py on every file containing RDSEED.

Files
- files.txt      the 20 extracted paths
- sites.tsv      one line per site: path, mnemonic, width, guard, refs
- summary.tsv    per-file counts by mnemonic+width and by guard class
- libstdcxx.tsv  libstdc++ random_device gate check (PASS/CHECK)
- run.log        log, ends with FINISHED

Result: 85 sites. All RDSEED16/32 sites are CPUID-gated (14 libstdc++
copies PASS; Botan 2 hand-checked). See RESULTS.md section 5.
