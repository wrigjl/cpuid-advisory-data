# CPUID Is Advisory: measurements and tools

Artifact for:

> Jason L. Wright and Thomas L. Baldwin. *CPUID Is Advisory: Hiding a
> Faulty Hardware RNG Instruction Does Not Disable It.* Submitted to
> IFIP SEC 2027.

DOI: TODO (reserved on Zenodo).
License: BSD-2-Clause (`LICENSE`) for the authors' own files. The
probe sources in `probes/` are dual-licensed BSD-2-Clause OR GPL-2.0.
Third-party files keep their own licenses (see "Third-party material").

## What this is

The paper asks whether hiding an x86 instruction's CPUID feature bit
stops the instruction from running, using AMD-SB-7055 (Zen 5 RDSEED
returning zero with CF=1) as the case. This record holds the raw
measurements behind every table and number in the paper, the tools
that produced them, and our notes on the vendor and kernel sources we
checked. It does not contain the defect itself, vendor manuals, or the
~57 GB of CachyOS packages (identified here by snapshot and hash).

Redactions: home-directory paths are shown as `~/`, and the root
filesystem UUID on kiriko's kernel command line was replaced with a
random UUID. In `data/rdseed-closure-20261126/C_closure_maxbound.csv`,
one crate name shaped exactly like a crates.io API token is replaced
by `REDACTED-token-shaped-name`; its crate id (573722) and other
fields are unchanged. Nothing else in the measurements was altered.

## Layout

```
RESULTS.md                 running summary of results, with sources
data/README.md             index of everything under data/
data/                      raw measurements (one file per run)
data/cachyos-20261125/     CachyOS v4 vs znver4 differential scan
data/debian13-widths-*/    Debian 13 RDSEED widths and gating
data/qt5-znver4-*/         Qt 5 znver4 on a masked Zen 5; Fig. 1 objdump
data/qt6-*/                Qt 6 package resolution and upstream commits
data/rdseed-closure-*/     crates.io reverse-dependency closures
data/sources/              retrieved sources we may redistribute, + notes
tools/                     scan and analysis scripts
probes/                    cpuid_free_probe, rdseed_stress,
                           rdseed_mask_toggle, headers, Makefile
linked-sources.sha256      URLs and SHA-256s of sources not included
```

## Paper-to-file map

| Paper | Claim | Files |
|---|---|---|
| Sect. 3, Tab. 2, Zen 5 bare metal | RDSEED runs with the kernel's mask; 27/27/21% CF=1 | `data/ilari-msr-toggle-20261015.txt`, `data/ilari-platform-20261015.txt` |
| Tab. 2, Zen 4 bare metal | Same MSR bit cleared by hand; 26/26/19% | `data/moira-msr-toggle-20261125.txt` |
| Sect. 3.4, Tab. 2, Intel bare metal | `clearcpuid=rdseed` leaves user CPUID=1; RDSEED 25%, RDRAND 100% | `data/kiriko-clearcpuid-{baseline,rdseed}-20261126.txt` |
| Sect. 3.3, Tab. 2, KVM guests | Intel #UD; AMD runs | `data/{kiriko,moira}-kvm-hidden-20261125.txt`, `data/ilari-kvm-hidden-20261126.txt`, `tools/kvm-hidden-probe/` |
| Sect. 3.3, Tab. 2, AWS | Fixed microcode; MSR not accessible | `data/aws-m8a-turin-20261126.txt` |
| Sect. 3.2 | MSR C001_1002 halves = leaf 7 EBX/EAX; PPR 57896 omits it | MSR files above; `data/sources/manuals-20261126.md` |
| Sect. 4.1 | Debian 13: 85 sites, all 16/32-bit RDSEED gated | `data/debian13-widths-20261126/`, `tools/debian13-widths/` |
| Sect. 4.2 | GCC 14 macros per `-march` | `data/gcc-march-macros-20261214.txt` |
| Sect. 4.2 | 7,842 packages, 595 ELFs, 215 packages; n2n and Qt 5 | `data/cachyos-20261125/`, `tools/cachyos-scan/` |
| Sect. 4.3, Fig. 1 | Qt 5 gate removed; addresses; run on masked Zen 5 | `data/qt5-znver4-20261126/`, `tools/qt5-znver4/` |
| Sect. 4.3 | Qt 6 resolves to Arch 6.12.1, no RDRAND/RDSEED | `data/qt6-20261126/`, `tools/qt6/` |
| Sect. 4.4 | rmath, rcrypto, 58 direct dependents, crypto-wallet-gen | `data/rdseed-closure-20261126/` |
| Sect. 5.3 | 0 zeros in 40.5 M successes; bound 7.4e-8 | `data/ilari-stress-run2-20261015/`, `probes/rdseed_stress.c` |
| Sect. 6 | `-march=znver4 -mno-rdrnd -mno-rdseed` defines neither macro | `data/gcc-march-macros-20261214.txt` |

TODO: re-check section numbers against the final PDF.

## Hardware and software

| Host | CPU | Microcode | Kernel |
|---|---|---|---|
| `ilari` | AMD Ryzen 9 9955HX (Zen 5, 1Ah/44h/0) | 0xb404024 (BIOS 1.02) | Debian 6.12.86+deb13 |
| `moira` | AMD Ryzen 9 7940HS (Zen 4) | 0xa704107 | Debian 6.12.118+deb13 |
| `kiriko` | Intel Core i5-13600H | 0x6134 | Debian 6.12.118+deb13 |
| AWS `m8a.medium` | AMD EPYC 9R45 (Zen 5, 1Ah/02h/1) | 0xb002176 (guest-visible) | Debian 6.12.74+deb13 cloud |

QEMU 10.0.13 for the KVM runs; GCC 14.2.0 (Debian 13) for builds and
the macro check; binutils 2.44 for disassembly.

## Reproducing

Building the probes (any x86-64 Linux with GCC; checked with GCC
14.2.0 on Debian 13; copied from the authors' `arm` repository at
commit 9fad465):

```
cd probes && make        # static cpuid_free_probe, rdseed_stress,
                         # rdseed_mask_toggle
./cpuid_free_probe       # unprivileged; 200,000 samples per form
```

Hiding RDSEED by hand on AMD (root; restore afterwards):

```
sudo ./rdseed_mask_toggle show|clear|set   # MSR 0xC0011002 bit 18
```

KVM guests with RDRAND/RDSEED hidden: `tools/kvm-hidden-probe/run.sh`
boots the host kernel with a static `init` that runs the probe under
`-cpu host`, `host,-rdseed` and `host,-rdrand,-rdseed`, then powers
off. It expects the probe sources (`probes/*.c`, `probes/*.h`) and
`init.c` in `~/cpuid-probe`, as when the runs were made.

Stress test (AMD-SB-7055 trigger as described on LKML):
`probes/rdseed_stress` runs one RDSEED thread per core and, for `mem`
phases, a memory-streaming thread on each SMT sibling holding 90% of
RAM. With no arguments it runs run 1's schedule. Run 2's schedule,
reconstructed from `data/ilari-stress-run2-20261015/out.txt` (the
command line itself was not logged):

```
./rdseed_stress 0.90 A0,rdseed32,120 \
  B01,rdseed32,60,mem ... B20,rdseed32,60,mem \
  C1,rdseed16,300,mem C2,rdseed64,120,mem C3,rdrand32,60,mem
```

CachyOS scan: `tools/cachyos-scan/run_all.sh SNAPDIR` fetches the
znver4 repos, scans each ELF, fetches and scans the v4 twins, and
diffs them. The 2026-11-25 snapshot came from
`mirror.cachyos.org/repo/x86_64_v4`; the mirror does not keep old
packages, so an exact rerun needs the packages themselves (available
on request) or a fresh snapshot. `tools/cachyos-scan/regate_all.sh`
and `compare_gates.py` produce `regate/`.

## Third-party material

Included, under their own licenses: Linux kernel source excerpts and
docs (GPL-2.0), linux-firmware's `amd-ucode/README`, the RISC-V
privileged spec excerpt (CC-BY-4.0), Rust `std_detect` (MIT or
Apache-2.0), systemd NEWS (LGPL-2.1), Qt documentation and commit
message excerpts, the CachyOS repo databases and signatures.

Not included; listed with URL and SHA-256 in `linked-sources.sha256`:

- AMD-SB-7055 (revision 2026-01-15)
- LKML threads: Message-IDs
  `20251016182107.3496116-1-gourry@gourry.net`,
  `20251018024010.4112396-1-gourry@gourry.net`,
  `9a27f2e6-4f62-45a6-a527-c09983b8dce4@cachyos.org`
- Intel spec updates 682436-042 (ADL004) and 740518-033 (RPL005)
- GCC 14.4.0 x86 Options page; libstdc++ `random.cc` at
  `releases/gcc-14.2.0`
- systemd commit `ffa047a03e4c`
- GCC PR116854 (gcc-bugs archive, 2024-09) and QTBUG-129193

Cited by document number only: AMD PPRs 57896 Rev. 3.00 and 57930
Rev. 3.00, AMD APM 24593 Rev. 3.42 / 24594 Rev. 3.36, Intel SDM
325462-091US, Arm ARM DDI 0487 M.b.

Related artifacts by the same authors: `rngrep` (Rust crate dataset,
doi:10.5281/zenodo.21270032) and `rdrand-replay-gap`
(doi:10.5281/zenodo.20599973), whose Debian 13 binaries Sect. 4.1
re-analyzes.

## Contact

Jason L. Wright, <jason@thought.net>.
