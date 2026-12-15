# data/

> **Published artifact:** some retrieved sources described below are
> not redistributed here (the AMD bulletin, the LKML mboxes, the Intel
> spec-update PDFs, scraped GitHub and GCC HTML pages, the gcc-bugs
> archive pages and `thread.txt`, and the Qt Jira exports). Their URLs
> and SHA-256s are in `../linked-sources.sha256`.

Raw measurements and retrieved sources behind the README's open items.
All from 2026-10-15 unless noted.
`ilari` is a Minisforum MS-A2: Ryzen 9 9955HX (family 1Ah, model 44h,
stepping 0), BIOS 1.02, microcode 0xb404024 (`amd64-microcode` held).

## Measurements on `ilari`

- `ilari-platform-20261015.txt`: DMI, AGESA string, CPU
  identification, kernel, dmesg RDSEED/microcode lines, microcode
  package state.
- `ilari-msr-toggle-20261015.txt`: MSR `0xC0011002` bit-18
  set/clear test with raw CPUID and `cpuid_free_probe`, before and
  after (open item 1).
  Transcribed from session output; the run left no log on `ilari`.
- `ilari-stress-run1-20261015.txt`: `rdseed_stress` default schedule,
  ~4 min (open item 2).
- `ilari-stress-run2-20261015/`: 30-minute run (open item 2).
  `out.txt` is the program output, `meta.txt` holds microcode, kernel,
  and start/end times, `temp.txt` is k10temp Tctl (m°C) every 30 s.
  Copied from `~/rdseed-run-20261015-214404/` on `ilari`.

Tools: `../../arm/x86-tests/rdseed_stress.c` and
`rdseed_mask_toggle.c`.
Run 1 used an earlier `rdseed_stress.c` whose fixed schedule is now
the default; the MSR test used an inline predecessor of
`rdseed_mask_toggle.c`.

## KVM guests with RDRAND/RDSEED hidden (2026-11-25)

- `moira-kvm-hidden-20261125.txt` (Ryzen 9 7940HS, Zen 4, microcode
  0xa704107) and `kiriko-kvm-hidden-20261125.txt` (i5-13600H, microcode
  0x6134); both kernel 6.12.118+deb13, QEMU 10.0.13.
  `cpuid_free_probe` natively, then in KVM guests with `-cpu host`,
  `host,-rdseed`, and `host,-rdrand,-rdseed`.
  Result: on Intel every hidden form raises #UD (VMX RDRAND/RDSEED
  exiting enforces the mask); on AMD every hidden form executes and
  returns entropy (SVM has no intercept, so the mask is advisory).
  rdrand16 / rdseed16 "CF1-but-zero" counts (0-6 of 200,000) match the
  1/65,536 chance rate.
- `moira-msr-toggle-20261125.txt`: bare-metal Zen 4 (7940HS,
  microcode 0xa704107). MSR `0xC0011002` bit 18 cleared on all 16 CPUs
  (`0x00000001f1bf97a9` -> `0x00000001f1bb97a9`), and raw CPUID then
  reports RDSEED=0. `cpuid_free_probe` (unprivileged): all three RDSEED
  forms still execute (CF=1 ~26/26/19%). Bit restored and verified;
  `/proc/cpuinfo` kept `rdseed` throughout (boot-time cache). Same MSR
  layout as `ilari` (high half = leaf 7 EAX). Script:
  `../tools/kvm-hidden-probe/msr_test.sh`.
- `ilari-kvm-hidden-20261126.txt` (Ryzen 9 9955HX, Zen 5, microcode
  0xb404024 unchanged, kernel 6.12.86+deb13, QEMU 10.0.13): same probe.
  The host kernel's Zen 5 mask reaches the guest: RDSEED=0 even with
  plain `-cpu host`. Every hidden form (RDSEED, and RDRAND with
  `-rdrand`) executes and returns entropy.
  QEMU was installed on `ilari` for this on 2026-11-26 (`apt update` +
  `qemu-system-x86`, 19 new packages, no upgrades or removals;
  `amd64-microcode` still held; BIOS untouched).
- Harness: `../tools/kvm-hidden-probe/` (`run.sh` boots the host
  kernel with a static `init` that runs the probe and powers off; no
  guest disk).

## CachyOS znver4 differential scan (2026-11-25)

- `cachyos-20261125/`: repo dbs + signatures (snapshot of
  `mirror.cachyos.org/repo/x86_64_v4`), manifests, per-package scan
  TSVs (`scan/<repo>/`), `twins.tsv`, `diff.tsv`, `run.log`.
  Packages themselves (~57 GB) stay on kiriko in
  `~/cachyos-scan/snap-20261125/pkgs/`; the v3 `xh` build used in the
  hand check is in `~/cachyos-scan/v3/`.
  `gate96.tsv`: `libstdcxx_gate.py` verdict for each of the 96 ELFs
  with RDSEED16/32 (92 PASS; the 4 CHECKs are hand-checked in
  `../RESULTS.md` §3b).
  Tools: `../tools/cachyos-scan/` (`run_all.sh`, `sites.sh`,
  `cpuid_distance.py`, `rdseed_refs.py`, `refs_pkg.sh`,
  `libstdcxx_gate.py`). Summary and hand check: `../RESULTS.md` §3.

- `cachyos-20261125/regate/`: gating recheck (2026-11-26).
  `profiles.tsv` (per-site guard labels from `gate_profile.py`, both
  builds), `gates_diff.tsv` (`compare_gates.py`), `jobs.tsv`,
  `hardlinks.tsv` (39 hard-linked paths not profiled separately),
  `regate.log`. Summary: `../RESULTS.md` §3c.

## Rust RDSEED16/32 closures (2026-11-26)

- `rdseed-closure-20261126/`: `rngrep` `revdep` closures on the pinned
  db-dump for seed classes A (`seedsA.csv`: rmath), B (`seedsB.csv`:
  rdrand, urng) and C (wrappers via `--wrappers
  irox-arch-x86-64,x86,safe_arch,typed_arch,vektor`); `*_closure.csv`
  lower bound, `*_maxbound` upper. `direct.txt` /
  `direct_versions.tsv`: the 58 direct dependents audited, with
  default version and `.crate` sha256 (all verified). The `.crate`
  files themselves stay on kiriko in
  `~/cachyos-scan/rdseed-closure/deps/`. Seed audit and results:
  `../RESULTS.md` §4.

## Qt 5 znver4 on a masked Zen 5 (2026-11-26)

- `qt5-znver4-20261126/README.txt`: runs of CachyOS's znver4
  `qt5-base` 5.15.19+kde+r97 on `ilari` (RDSEED masked) in an Arch
  container. It records package/library hashes, the qtbase commit, the
  `QRandomGenerator::system()` output with `qt_cpu_features` still 0,
  strace, the static call-site analysis, and `qtdiag`'s SIGABRT. Source
  for `RESULTS.md` §3e.
- `qt5-znver4-20261126/qt5deps.tsv`: the 286 znver4 packages depending
  (transitively) on `qt5-base`; `qt5imports.tsv`: per-package ELF
  imports of `qDetectCpuFeatures`/`qt_cpu_features` (only `qtdiag`).
  Tools: `../tools/qt5-znver4/`.

## Qt 6 on a znver4 install (2026-11-26)

- `qt6-20261126/README.txt`: where `qt6-base` resolves on a znver4
  install (Arch `[extra]` 6.12.1-1), the static check (no RDRAND/RDSEED
  in its 91 ELFs), the upstream commits and the releases they shipped in,
  and the ilari run. Source for `RESULTS.md` §3f.
  `arch-extra-qt6-base-desc.txt` (db entry), `repo-order.txt` (db and
  installer hashes, `install-znver4-repo.awk` excerpt),
  `qtbase-commits.txt` (commit messages).

## GCC -march feature macros (2026-12-14)

- `gcc-march-macros-20261214.txt`: `gcc -dM -E` on `kiriko` (GCC
  14.2.0-19, Debian 13). `__RDSEED__`/`__RDRND__` are defined for
  `znver1`-`znver5` and for `-march=native` (kiriko reports RDSEED, so
  native adds `-mrdseed`); not for `x86-64-v3`/`-v4`, nor for
  `-march=znver4 -mno-rdrnd -mno-rdseed`. Source for paper Sect. 4.2
  and the Sect. 6 `-mno-rdseed` recommendation.

## Retrieved sources (`sources/`)

- `amd-sb-7055-20261015.html`: AMD-SB-7055, revision 2026-01-15.
- `lkml-price-v1-thread.mbox`: lore
  `20251016182107.3496116-1-gourry@gourry.net` and replies
  (via the lore.jethome.com mirror; lore.kernel.org blocked the
  fetch).
- `lkml-price-v2-thread.mbox`: lore
  `20251018024010.4112396-1-gourry@gourry.net` and 20 replies
  (Petkov, Donenfeld, Snowhill, Macieira).
- `lkml-cachyos-report.mbox`: lore thread of
  `9a27f2e6-4f62-45a6-a527-c09983b8dce4@cachyos.org` (Peter Jung,
  2025-11-03, replying to the tip-bot commit of `607b9fb2ce24`), fetched
  2026-11-26 via lore.jethome.com.
- `linux-firmware-amd-ucode-README-main-20261015`: current
  `amd-ucode/README` from `main`.
- `sources/compile-time-20261214/`: GCC PR116854 thread (gcc-bugs
  archive), QTBUG-129193 (Jira REST export), and Linux commit
  `c49a0a80137c` (AMD 15h/16h RDRAND hide). See its `README.md`.
- `../linux-firmware-amd-ucode-history-20261015.txt`: per-commit
  history of the family 1Ah model 44h and Turin C1 entries.
