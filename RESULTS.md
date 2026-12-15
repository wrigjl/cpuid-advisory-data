# Results so far (updated 2026-11-26)

Running summary of measured results for Paper 5. Raw data is indexed in
`data/README.md`; open work is in `PLAN.md`.

## 1. Hiding the bit doesn't stop the instruction (AMD)

| Host | How hidden | CPUID says | RDSEED16/32/64 | Source |
|---|---|---|---|---|
| `ilari` Zen 5 (9955HX, ucode 0xb404024) | kernel `607b9fb2ce24` clears MSR `0xC0011002` bit 18 at boot | RDSEED=0 | execute, CF=1 ~27/27/21% | `data/ilari-*-20261015*` |
| `moira` Zen 4 (7940HS, ucode 0xa704107) | same MSR bit, cleared by hand | RDSEED=0 | execute, CF=1 ~26/26/19% | `data/moira-msr-toggle-20261125.txt` |

- Same MSR layout on both generations: low 32 bits = CPUID leaf 7
  EBX, high half = leaf 7 EAX. Measured, not documented: the Family 1Ah
  PPR (57930 Rev. 3.00) documents the CPUID override MSRs C001_1003-1005
  (C001_1004 bit 62 = RDRAND) but omits C001_1002, and its leaf-7 EBX
  entry, unlike leaf 1's, carries no "can be over-written" note
  (`data/sources/manuals-20261126.md`).
- `/proc/cpuinfo` doesn't change when the MSR does (the kernel caches
  features at boot).
- No defect seen on `ilari`, an affected part (AMD-SB-7055 lists
  Ryzen 9000HX; 0xb404024 < Linux's 0x0b404035): 0 zero-with-CF=1 in
  40.5 M rdseed32 successes under memory pressure (44.6 M including
  phase A0), 95% bound 7.4e-8. The null bounds the rate; it doesn't
  show the part is unaffected (README item 2).

## 2. Hypervisor masking: enforced on Intel, advisory on AMD

KVM guests booted with `-cpu host,-rdseed` and `host,-rdrand,-rdseed`
(QEMU 10.0.13, host kernel 6.12.118):

| Host | Hidden RDSEED | Hidden RDRAND |
|---|---|---|
| `kiriko` Intel i5-13600H | **#UD** (all 3 sizes) | **#UD** |
| `moira` AMD Zen 4 | **executes** | **executes** |
| `ilari` AMD Zen 5 | **executes** (hidden even with plain `-cpu host`: the host kernel's mask carries into KVM's CPUID) | **executes** |

Mechanism: VMX has RDRAND/RDSEED exiting, so KVM can turn a hidden
instruction into #UD. SVM has no intercept for either, so on AMD a
hypervisor can only hide the bit. Sources (`data/sources/manuals-20261126.md`):
Intel SDM 325462-091US Vol. 3 Table 27-7 (secondary controls bit 11
RDRAND exiting, bit 16 RDSEED exiting) and §28.1.3; AMD APM Vol. 2
(24593 Rev. 3.42) Table B-1, whose intercept vectors list no RDRAND or
RDSEED intercept. KVM (`data/sources/linux-20261126/`, same in 6.12.118
and master): `vmx_adjust_sec_exec_exiting` keeps RDRAND/RDSEED exiting
on whenever the guest's CPUID lacks the feature, and both exit reasons
go to `kvm_handle_invalid_op`, which queues #UD; `svm.c` never mentions
either instruction. (A second Intel generation on `ashe` was dropped:
the #UD comes from the VMX control and KVM, not the microarchitecture.)
Data: `data/{kiriko,moira}-kvm-hidden-20261125.txt`,
`data/ilari-kvm-hidden-20261126.txt`.

**Cloud Turin (AWS EC2 m8a.medium, us-west-2, 2026-11-26 MST).** EPYC 9R45,
family 1Ah model 02h stepping 1, guest-visible microcode `0xb002176`,
past the `0x0b00215a` fix in `zen5_rdseed_microcode`; Nitro (KVM).
Official Debian 13 AMI, kernel 6.12.74.
- RDSEED **not hidden**: CPUID.7:EBX = `0xf1bf07ab` (bit 18 set), no
  "RDSEED32 is broken" message, `rdseed` in `/proc/cpuinfo`.
- All six forms execute. RDSEED CF=1 is only ~3.5-4% (7.0k-8.0k of
  200k) vs ~20-27% on bare-metal ilari/moira, presumably contention on
  the shared host. No zero-with-CF=1 for RDSEED.
- MSR `0xC0011002` is **inaccessible from the guest**: `rdmsr` and
  `wrmsr` both fail and the guest kernel logs "Write to unrecognized
  MSR". So in a cloud guest, Linux's Zen 5 mitigation can't hide the
  bit from user space: on old microcode the guest kernel would only clear
  its own cap, and user CPUID would show whatever the hypervisor
  advertises (inferred; not observed, since this host is patched).
- `rdseed_stress` needs an SMT sibling; m8a has 1 thread per core.
Data: `data/aws-m8a-turin-20261126.txt`.

**Bare-metal Intel (`kiriko`, i5-13600H, ucode 0x6134, 6.12.118,
2026-11-26).** Booted once with `clearcpuid=rdseed`:
- The kernel logs "Clearing CPUID bits: rdseed", taints itself `S`
  (CPU_OUT_OF_SPEC), and drops `rdseed` from `/proc/cpuinfo`.
- User-space CPUID **still reports RDSEED=1**, and all six forms
  execute with the same CF=1 rates as the baseline boot (~25% RDSEED,
  100% RDRAND).
- So on Intel bare metal the OS's hiding is kernel-internal only. There
  is no CPUID override MSR like AMD's C001_1002; CPUID faulting
  (`cpuid_fault`, present here) could make CPUID lie to a process but
  can't make RDSEED fault. Only VMX RDSEED exiting enforces the bit.
Data: `data/kiriko-clearcpuid-{baseline,rdseed}-20261126.txt`.

## 3. CachyOS `-march=znver4` builds barely change RDRAND/RDSEED use

Snapshot 2026-11-25 of `mirror.cachyos.org/repo/x86_64_v4`:
the three znver4 repos (7,842 packages, ~51 GB), each package with
RDRAND/RDSEED compared against its v4 build (same toolchain, only
`-march` differs). Only `znver4`/`znver5`/`native` define
`__RDSEED__`/`__RDRND__` (GCC 14.2); `x86-64-v3`/`-v4` don't.
Data: `data/cachyos-20261125/`. Build flags: CachyOS's published
znver4 build container sets `CFLAGS="-march=znver4 -O3 ..."` but
`RUSTFLAGS="-C target-cpu=x86-64-v4"`, and the v4 twin
`-march=x86-64-v4 -mtune=generic` (`data/sources/cachyos-docker-makepkg-20261126/`,
since 2025-04-09; before that znver4 C builds used the v4 flags).
`.BUILDINFO` records no CFLAGS; n2n and Qt 5 below independently show
`__RDSEED__` defined in the znver4 C/C++ builds.

- 215 of 7,842 packages contain RDRAND or RDSEED; 595 ELFs in all.
- 578 ELFs have an identical RDRAND/RDSEED profile in both builds.
- 96 ELFs have RDSEED16/32 that the function-level heuristic calls
  ungated. Their *profiles* match in both builds, but a matching
  profile doesn't prove the gate survived (see Qt 5 below). All 96 are
  checked in §3b.

### Hand check of the 17 ELFs that differ

| ELF | Label | Verdict |
|---|---|---|
| `n2n` `edge`, `supernode` | znver4-only | **Real compile-time exposure.** `n2n_seed()` uses `#ifdef __RDRND__` / `#ifdef __RDSEED__` and no CPUID check (src/random_numbers.c, 3.1.1). znver4 build runs `rdrand %rax` and `rdseed %rdx` retry loops unconditionally; v4 build has none. 64-bit forms only, so not exposed to the Zen 5 defect, but a clean example of a gate the compiler removes. Mixed into a seed with time/clock/getrandom, not used alone. |
| `linux-cachyos-headers`, `-deckify-headers`, `-deckify-dbg` `vmlinux` | znver4-only | **Out of scope.** Kernel images, not user space; the kernel's own RDRAND/RDSEED use honors its cpufeature mask. Labelled znver4-only only because the v4 twin is a different version (7.3.6-1 vs -2; deckify 7.3.5 vs 7.3.6; dbg has no twin). |
| `xh`, `qsv` | znver4-only | **Not march-caused.** No v4 twin; compared `xh` against CachyOS's v3 build: the RDRAND64 loop is byte-identical hand-written assembly (AWS-LC/ring `CRYPTO_rdrand_multiple8_buf` style: rejects 0 and all-ones, `endbr64`/`int3` padding), called via a cached capability flag. `qsv` has the same routine. |
| `android-tools` `lpadd` | gate-lost | **Heuristic artifact.** Two BoringSSL assembly leaves (`CRYPTO_rdrand`, `CRYPTO_rdrand_multiple8_buf`), identical in both builds; callers check cached `OPENSSL_ia32cap_P`. Only objdump's symbol attribution differs. |
| `botan` `libbotan-3.so` | gate-lost | **Still runtime-gated.** RDRAND64 sites go 1 -> 10 from inlining of `Processor_RNG`, whose constructor throws unless `HWRNG::is_available()`. The RDSEED loop is **32-bit** (`_rdseed32_step`) in both builds, preceded by `Botan::CPUID::state()` in znver4; source guards it with `CPUID::has(CPUID::Feature::RDSEED)`. `CPUID::has()` has no compile-time shortcut, and `detect_cpu_features` is a pure runtime CPUID.7:EBX[18] read (§3d). |
| `scrypt`; `spiped` `spipe`, `spiped`; `tarsnap` (5 binaries) | changed | **Still runtime-gated.** libcperciva's unrolled `rdrand %edx`/`%eax` block (RDRAND32) is inlined twice in znver4, each copy 30-164 bytes after a CPUID; v4 has one out-of-line copy reached via a cached flag. Count doubles only because of the inlining. |

### 3b. The 96 ELFs with RDSEED16/32 (all checked, 2026-11-25)

Checked with `tools/cachyos-scan/libstdcxx_gate.py`, which passes an
ELF only if every RDSEED routine is reached through a `lea` inside a
block enabled by a CPUID.7:EBX[18] test (`and $0x40000` / `bt $0x12`),
following conditional jumps inside that block, and no direct call/jmp
reaches the routine. Hand traces checked the tool on the system
`libstdc++.so.6.0.36`, `cc1` (GCC 16), `godot`, `cc1` (GCC 15), and
`nvhpc` `llc`.

| Group | ELFs | Verdict |
|---|---:|---|
| libstdc++ `std::random_device` (system lib, GCC 15/16 toolchains incl. cross and mingw, NVIDIA nsight/nvhpc/gtpin, dart, godot, dolphin, play, kfr, openbabel, p2pool, linyaps, lua-language-server, sysdig) | 92 | **PASS: runtime-gated.** `_M_init` runs CPUID leaf 7, tests bit 18, and only then stores a pointer to the RDSEED32 routine (`__x86_rdseed`, and the RDRAND-fallback variant). Because it reads CPUID directly, it respects the kernel's Zen 5 mask and an AMD hypervisor's hidden bit. Note for the paper: libstdc++'s RDSEED path is the **32-bit form**, so on a CPU where the bit is visible and the defect live, `std::random_device("rdseed")` (and the default token when RDSEED is preferred) draws from it. |
| `lib32-gcc-libs` `libstdc++.so` (i386) | 1 | **Gated (by hand).** Same `_M_init`; the `lea -0x2386c8(%edi)` after the leaf-7 test resolves through the GOT base (`%edi` = 0x31e698 = `.got`) to the RDSEED32 routine at 0xe5fd0. The checker can't resolve GOT-relative leas. |
| `botan` | 1 | Runtime-gated by `Botan::CPUID` (§3 table). |
| `python-pyvex` `libpyvex.so` | 1 | **Out of scope.** `amd64g_dirtyhelper_RDSEED`, VEX's emulation helper: runs a host RDSEED when an *emulated* guest executes one. |
| **`qt5-base` `libQt5Core.so.5.15.19`** | 1 | **Gate removed by `-march=znver4`.** See below. |

**Qt 5 (KDE 5.15.19 branch).** v4 build: `qRandomCpu` loads
`qt_cpu_features`, tests `$0x100000` (Qt's RDSEED bit), and only then
calls a separate routine with an RDSEED64 loop plus an **RDSEED32** tail
for an odd final word. znver4 build: that test is gone, and
`qRandomCpu` runs the RDSEED64 loop and RDSEED32 tail straight from its
entry. Qt's `qCpuHasFeature()` folds to true when the feature is in
`qCompilerCpuFeatures`, which `-march=znver4` sets.
The per-ELF profile was identical in both builds
(`rdseed32:1;rdseed64:1`), so the differential labelled it `same`.
Lesson for the method: compare gating, not counts.
Both builds contain Qt's startup check ("Incompatible processor. This
Qt build requires the following features: ... rdseed"). Earlier I read
that as a startup abort on a masked Zen 5. **It isn't one:** see §3e.
In the znver4 build the check almost never runs, so a masked Zen 5
silently executes RDSEED64 and the RDSEED32 tail, and
`QRandomGenerator::system()` returns that output raw.

**Bottom line for §4 of the paper (revised).** Compile-time targeting
removed a CPUID gate in two packages: n2n (64-bit forms, not defective)
and **Qt 5** (64-bit loop plus a **32-bit tail**). On a masked Zen 5,
Qt 5 executes RDSEED anyway (the startup check never runs in normal
apps, §3e). It is the one case found where software issues the
defective form past the OS mask, and returns it raw from a
"cryptographically secure" API. Everything else with
RDSEED16/32 (92 libstdc++ copies, Botan) is runtime-gated and respects
the mask. That mask is what saves them, which is the paper's point:
take it away (a hypervisor that doesn't mask, a pre-fix kernel) and the
same gated code uses the defective 32-bit form.
The other positive finding for the paper is **Botan**. Its RDSEED entropy
source uses the defective 32-bit form, so on a CPU where the defect is
live and RDSEED is visible (unmasked microcode, or a hypervisor that
doesn't mask), it would draw from faulty output. Its CPUID check makes
it respect the kernel's mask on bare metal. Under an AMD hypervisor
that hides the bit, the check still skips RDSEED because CPUID says
no, so the hazard is only where the bit is visible and the defect
live. How Botan handles zero-with-CF=1 is in §3d. In short, it
accepts the value, but it credits RDSEED with no entropy, so a faulty
value can't weaken its RNG.

### 3d. Botan 3.14.1: detection and zero handling (2026-11-26)

Source: tag `3.14.1` (`01af88c`, the CachyOS package version); the
znver4 `libbotan-3.so` was cross-checked by hand.

- **Detection is runtime only.** `CPUID::CPUID_Data::detect_cpu_features`
  (`src/lib/utils/cpuid/cpuid_x86/cpuid_x86.cpp`) executes CPUID leaf 7
  subleaf 0. It sets Botan's `RDSEED` bit (bit 11 of its feature word)
  from EBX bit 18, and `RDRAND` from leaf 1 ECX bit 30. It has no
  `__RDSEED__`/`__RDRND__` shortcut, so `-march=znver4` can't fold it.
  The result is cached once in `CPUID::state()`. `BOTAN_CLEAR_CPUID=rdseed`
  can clear bits, but it can't set them. In the znver4 binary,
  `Intel_Rdseed::gather` tests `testb $0x8,0x1(g_cpuid)` (bit 11) before
  the loop, both on the fast path and after the guard-init call. So an
  OS mask stops it.
- **No zero check.** `read_rdseed` (`src/lib/entropy/rdseed/rdseed.cpp`)
  runs `rdseed %e..; adcl $0` (RDSEED32). It keeps any CF=1 value,
  including 0, and retries a CF=0 result up to 1,024 times with `pause`.
  It gathers up to 256 words (1 KiB), and stops polling on the first
  exhausted retry.
- **But RDSEED is credited zero entropy.** `gather` ends with
  `acc.add(seed, 0)` ("RDSEED is used but not trusted"). The bytes go
  into the RNG as additional input. The default source list
  `{"rdseed", "hwrng", "getentropy", "system_rng", "system_stats"}`
  keeps polling until the goal is met, and the entropy is credited from
  `getentropy`/`system_rng`. RDRAND (`hwrng`, `Processor_RNG`; 64-bit on
  x86-64) also has `trusted() = false`, so it is credited zero too.
- **Consequence.** Botan does execute the defective form whenever
  RDSEED is visible. But its default RNGs never depend on it, because
  an all-zero RDSEED stream changes only uncredited additional input.
  The exposed case is narrow: an application that calls
  `Processor_RNG` or `Intel_Rdseed` directly as its only source. That
  is RDRAND64 for `Processor_RNG`, which isn't defective. Botan is
  therefore the paper's example of the right design: gate on CPUID,
  and don't trust the instruction's output. It is not an exposure.

### 3e. Qt 5 on a masked Zen 5: no abort, raw RDSEED (2026-11-26)

Source: KDE `qtbase` `kde/5.15` @ `46aa583` (`git describe` =
`v5.15.19-lts-lgpl-97`, i.e. the package's `+kde+r97`). Binary: the
snapshot's znver4 `qt5-base`, run on **ilari** (kernel masks RDSEED;
`/proc/cpuinfo` shows `rdrand` but not `rdseed`) in an Arch container.
Evidence: `data/qt5-znver4-20261126/`; programs in `tools/qt5-znver4/`.

- **Why no abort.** The check is in `qDetectCpuFeatures()`
  (`src/corelib/tools/qsimd.cpp:544-574`). It aborts if the detected
  features lack any of `qCompilerCpuFeatures`. But Qt 5 runs detection
  *lazily*: `qCpuFeatures()` calls it the first time a
  `qCpuHasFeature(X)` isn't folded, and `qCpuHasFeature(X)` folds to
  true whenever X is in `qCompilerCpuFeatures`. Under `-march=znver4`
  every feature QtCore tests folds. So in the znver4 `libQt5Core`,
  `qDetectCpuFeatures` has **one** caller: the feature dump printed when
  `libQt5Core.so` is executed directly. `qt_cpu_features` is read only
  there and in the detector itself.
  Across all 286 znver4 packages that depend on `qt5-base`, the only ELF
  that imports either symbol is **`qtdiag`** (qt5-tools).
- **Measured.** A minimal program calling
  `QRandomGenerator::system()->fillRange(buf, 5)` completed, and so did
  the same call after constructing `QCoreApplication`.
  `qt_cpu_features` stayed `0x0` (never initialised) in both, and
  through twelve everyday QtCore operations (QString UTF-8/Latin-1, QUrl,
  QSettings, QProcessEnvironment, JSON, QDateTime, QDir).
  `strace` shows no 20-byte `getrandom` and no `/dev/urandom` open, so the
  five words are RDSEED output: two RDSEED64, then the RDSEED32 tail.
  Only `qtdiag` aborts: "Incompatible processor ... rdseed", SIGABRT
  (exit 134).
- **Zero handling.** `qt_random_rdseed` stops at the first CF=0 and
  `qRandomCpu` fills the rest with RDRAND (10 retries), then
  `getrandom`. It does **not** check values, so a 0 with CF=1 is kept.
  `SystemGenerator::generate` (`src/corelib/global/qrandom.cpp:320`)
  copies `qRandomCpu`'s words straight into the caller's buffer, with no
  mixing or conditioning. Separately, `checkRdrndWorks()` (QTBUG-69423,
  the Zen 2 all-ones RDRAND guard) is called only from detection. So in
  znver4 builds it never runs either.
- **Consequence.** On a masked Zen 5 the mask is purely advisory to
  every znver4 Qt 5 app. This is the paper's thesis in a shipped
  distribution package. The 32-bit tail runs whenever the caller asks
  for an odd number of words. On a part where the defect is live (Turin
  below `0x0B00215A`, or any unmasked case), `QRandomGenerator::system()`
  can return the defective zero values directly to callers that the Qt
  documentation tells are getting secure randomness. On Intel or older
  AMD parts without RDSEED, the same build would #UD instead.
- **The LKML abort is Qt 6 behaviour.** The thread's code links point to
  `qtbase` `dev` (`src/corelib/global/qsimd.cpp`, Qt 6). Macieira's "Qt
  always uses the 64-bit variant" also describes Qt 6, since Qt 5.15 has
  the 32-bit tail. Qt 6 runs detection eagerly, which gives the early
  abort; see §3f.

### 3f. Qt 6 on a znver4 install: generic build, fixed upstream (2026-11-26)

Evidence: `data/qt6-20261126/`; program `tools/qt6/qt6rng.cpp`.

- **Source of the package.** CachyOS's znver4 repo setup orders
  `[cachyos-znver4]`, `[cachyos-core-znver4]`, `[cachyos-extra-znver4]`,
  `[cachyos]`, then Arch. None of the CachyOS repos has `qt6-base`, so it
  resolves to **Arch `[extra]` `qt6-base` 6.12.1-1**, a generic x86-64
  build (hash checked against `extra.db`). No `-march` is involved.
- **Upstream removed the hazard.** Two Thiago Macieira commits, both
  2025-11-07 and both reviewed by Donenfeld:
  - `5a685653b890`, "QRandomGenerator: remove direct use of HW
    instructions". After this, `system()` uses only the OS generator.
  - `1a6ec63b9b63`, "qsimd/x86: Remove detection of RDRND and RDSEED". It
    cites the CachyOS LKML report, and its message says QtCore will "not
    refuse to load when compiled with an -march= flag that specifies the
    feature should be present, but is missing at runtime".

  They first shipped in **6.11.0** and in **6.10.2** (2026-01-29), but
  not 6.10.1. `Pick-to` also lists 6.8 and 6.5, which are LTS. **Qt 5.15
  did not get them** (§3e).
- **Verified.** No ELF among the package's 91 contains RDRAND or RDSEED.
  In the v6.12.1 source, `qRandomCpu` is gone and RDRND/RDSEED are out of
  `_compilerCpuFeatures`. So even a `-march=znver4` Qt 6.12 build can't
  abort over RDSEED. Detection still runs eagerly, from the
  `Q_DECL_INIT_PRIORITY(01)` initializer.
  On ilari (masked): `qt_cpu_features = 0x800000001ebfffff` even without
  `QCoreApplication`, so detection ran at load and didn't abort. The
  `system()` fill came from `getrandom(…, 20, 0)`.
- **What this means for the October 2025 breakage.** Peter Jung's report
  says users "can not get properly into the graphical interface" on
  `-march=znver5` builds, but it names no package. The fits are a
  CachyOS-built Qt 6 from before 6.10.2, which detects eagerly and
  required RDSEED, or some other eagerly checking binary. Qt 5.15 from
  today's znver4 repo doesn't fit, because it doesn't abort (§3e). I
  haven't verified which packages CachyOS shipped in Oct 2025, and the
  paper should say so.
- **For the paper.** Qt is a vendor-response case study. Qt 6 fixed the
  problem in two ways: it stopped treating CPU RNG instructions as
  compile-time features, and it stopped using them at all, deferring to
  the OS, which can mask them. Qt 5.15, still shipped in a znver4 build,
  keeps both problems. The kernel's CPUID mask is advisory to it, and it
  returns raw RDSEED output.

## 4. Rust crates with RDSEED16/32: seed audit (2026-11-26)

Seeds for the `[N]` closure: every crate in `../rngrep/results/
callsites.csv` with a non-test, in-scope RDSEED16/32 site. All eight
`.crate` files are verified against the pinned db-dump's `tar_sha256`
(crates.io stores the `.crate` SHA-256 there, in PostgreSQL `\x` hex).
`urng-0.8.0` is gone from crates.io (404) and came from the archived
corpus on kiriko (`~/corpus-2026-07`).

| Crate | sha256 (`.crate`) |
|---|---|
| rmath-0.1.5 | `4bb6c3c9c8b008ed9e7a1bde46c2ab71b93c2e4c47cabee54755077bb4414928` |
| typed_arch-0.1.1 | `4569dd18f82f3466f23375b14c8c9e0115e79f54610358f19837c66dcd004ea4` |
| vektor-0.2.2 | `de6c97230e7af15e27b3fab02f07c3909018d5e5ad9fe2f1e0f8fc984d1d1db0` |
| irox-arch-x86-64-0.1.2 | `06ce4d23c2b7ea63fbf38d168146968765cef784c6dbb288a7a4d331075d9190` |
| urng-0.8.0 | `db427185031579bbf9ec3659b61452c5e876190dbd77de1a8f95733f304a1a06` |
| rdrand-0.9.0 | `84448986e59427c795b929d8dbe12d176275c7d0887ee48098c35b7206f51bae` |
| safe_arch-1.0.0 | `1f7caad094bd561859bcd467734a720c3c1f5d1f338995351fefe2190c45efed` |
| x86-0.52.0 | `2781db97787217ad2a2845c396a5efe286f87467a5810836db6d74926e94a385` |

rngrep's categories were built for rr (does a runtime check exist that
rr can intercept via CPUID?), and they lump `#[target_feature(enable)]`
with `#[cfg(target_feature)]` as `compile_time`. For this paper the
question is different: does the RDSEED16/32 run *without* a runtime
CPUID check, so the OS mask can't stop it? So the audit regroups them:

| Class for the paper | Crate | rngrep said | What the code does |
|---|---|---|---|
| **A. Own RNG logic, no runtime check** | `rmath` | compile_time | `DefaultSeed<u32>::seed()` calls a `#[target_feature(enable="rdseed")]` fn running `_rdseed32_step` with no detection. On x86/x86_64 `DefaultSeed` is the only seed source; the crate docs use `DefaultSeed::<u32>` and seed `CryptoRand` from it. Runs under the mask (and #UDs on CPUs without RDSEED). u64/usize use RDSEED64. |
| **B. Own RNG logic, runtime-gated** | `rdrand` | unconditional | `RdSeed::new()` checks CPUID at runtime; on AMD it requires family >= 0x17 and leaf 7 bit 18, so it respects the Zen 5 mask (`new_unchecked()` bypasses). Once built, `try_next_u32()` on x86_64 is RDSEED32. Exposed like libstdc++: only where the bit is visible and the defect live. (Non-AMD branch tests `cfg!(target_feature = "rdrand")`, the wrong feature; irrelevant here.) |
| | `urng` | unconditional | `rdseed32_once()` is only called after `is_x86_feature_detected!("rdseed")`, inside the non-default `seedgen` feature. rngrep missed the gate because it's in the caller. Note: std folds `is_x86_feature_detected!` to `true` when built with `+rdseed` (`target-cpu=znver4`, `native`), eliding the check, the Rust analogue of Qt 5. |
| **C. Intrinsic wrappers (caller decides)** | `irox-arch-x86-64` | unconditional | *Safe* `pub fn rdseed32()` with no check (callers don't even need `unsafe`). Its own `seed()` uses RDSEED64. |
| | `x86` | unconditional | `unsafe fn rdseed16/rdseed32` ("Will crash if RDSEED instructions are not supported"). |
| | `safe_arch` | unconditional | Safe `rdseed_u16/u32`, but the module only exists under `#![cfg(target_feature = "rdseed")]`, so only in `+rdseed` builds. |
| | `typed_arch` | compile_time | `#[target_feature]` typed re-exports of `std::arch`. Bug: its `_rdseed32_step` calls `_rdrand32_step`, so only `_rdseed16_step` is real RDSEED. |
| | `vektor` | compile_time | `#[target_feature]` re-exports of `_rdseed16_step`/`_rdseed32_step`. |

Consequences for the closure:
- **Class A (`rmath`) is the only crate whose own code issues RDSEED16/32
  past the mask.** Its closure is the headline `[N]` lower bound.
- **Class B** crates respect the mask; their closure belongs with
  libstdc++ ("exposed if the bit is visible and the defect live", plus
  `urng` under `+rdseed` builds).
- **Class C** closure is an upper bound on *potential* callers. Tightening
  it means scanning direct dependents' sources for calls to the 16/32
  APIs (`rdseed32`, `rdseed16`, `rdseed_u16/u32`, `_rdseed16_step`,
  `_rdseed32_step`) in the corpus.

### 4b. Reverse-dependency closures (2026-11-26)

`rngrep` `revdep` (unchanged since its 2026-07-09 build) on the pinned
db-dump (2026-07-08-020028, sha256 `af2a04c1...` matches
`snapshot.toml`). Lower bound = default-linked edges; upper =
`--include-optional`. Seeds are excluded from their own closures; their
own downloads are listed separately. Data: `data/rdseed-closure-20261126/`.

| Class | Seeds (own downloads) | Bound | Crates | Direct | Closure downloads |
|---|---|---|---:|---:|---:|
| A | rmath (10.2 K) | lower = upper | 1 | 1 | 6.6 K |
| B | rdrand (39.5 M), urng (495) | lower | 74 | 5 | 15.4 M |
| | | upper | 226 | 6 | 28.2 M |
| C | safe_arch (57.7 M), x86 (2.4 M), vektor, typed_arch, irox-arch-x86-64 | lower | 1,588 | 47 | 150 M |
| | | upper | 210,131 | 52 | 167 G (47% of corpus) |

C's upper bound runs through optional edges (via `wide`) and isn't an
exposure figure.

**Who actually reaches 16/32-bit RDSEED.** All 58 direct dependents
of B and C, at their default versions, were fetched, verified against
the dump's `tar_sha256`, and searched for the relevant APIs:
- **B (`rdrand`/`urng`).** Only `RdSeed::next_u32()` reaches RDSEED32
  (`fill_bytes` uses the 64-bit step on x86_64).
  `tor-llcrypto` (Arti), `sgx_ucrypto`, `liana`, `sev`: `RdRand`
  only, **not exposed**. `hddwiper`: `RdSeed` through `fill_bytes`
  only, **not exposed**. `crypto-wallet-gen`: `RdSeed` behind a
  `CompositeRng` whose `next_u32()` passes through, so a u32 draw uses
  RDSEED32, but every output is XORed with HC-128 and jitter-RNG
  output, so a zero RDSEED can't weaken it. And `RdSeed::new()` is
  runtime-gated, so the mask stops it anyway. No `urng::seedgen` users.
- **C (wrappers).** None of the 52 direct dependents calls `rdseed16`,
  `rdseed32`, `rdseed_u16`, `rdseed_u32`, `_rdseed16_step` or
  `_rdseed32_step`. The one textual hit, `devela`, re-exports
  `safe_arch`'s `rdseed_u16/u32` behind `feature = "dep_safe_arch"` +
  `target_feature = "rdseed"`; it's reached only through optional
  edges (not in the lower-bound closure).
- **A (`rmath`).** One dependent, `rcrypto` (6.6 K downloads; no
  dependents of its own). Checked 2026-11-26 on all three versions that
  depend on `rmath` (0.1.1, 0.1.2, 0.2.0; `.crate` SHA-256s match the
  dump): **its library code never constructs a seed.** RSA, DSA, ECDSA,
  elliptic-curve and IV code take a caller-supplied
  `IterSource<u32>`/`Source<u32>`. Every `DefaultSeed::<u32>::new()` call
  is in a `*_test.rs` module declared `#[cfg(test)]`; `build.rs` only
  probes aes/sse2/sha, and the benches and Readme don't touch `rmath`'s
  RNG. So `rcrypto` reaches RDSEED32 only if *its* caller seeds with
  `DefaultSeed::<u32>`, the pattern its own tests and `rmath`'s docs
  show. It is a pass-through, not an independent exposure.

**`[N]` for the abstract.** Across the 2026-07 crates.io snapshot,
the only Rust code found that issues RDSEED16/32 past an OS CPUID mask
is `rmath` (10.2 K downloads). Its one dependent, `rcrypto`, issues
RDSEED32 only if its own caller seeds it from `DefaultSeed::<u32>`. Widely used RDSEED wrappers (`rdrand` 39.5 M, `safe_arch`
57.7 M downloads) have no default-linked direct dependent that uses
their 16/32-bit RDSEED paths. So the Rust ecosystem's exposure is
*negligible today*, while the *mechanism* (safe or unchecked wrappers
for the defective forms, and `is_x86_feature_detected!` folding
under `+rdseed`) is widespread. Suggested abstract wording: drop "[N]
packages could seed keys from faulty output"; say instead that common
libraries expose the defective forms without checks, with libstdc++
and Qt 5 as the concrete cases.

### 3c. Gating recheck of all 595 CachyOS ELFs (2026-11-26)

`tools/cachyos-scan/gate_profile.py` labels every RDRAND/RDSEED site
`inline` (inside a block opened by a bit test and branch), `caller`
(its routine is referenced from such a block) or `none`;
`compare_gates.py` flags an ELF `weaker` if any (mnemonic, width) class
has fewer guarded or more unguarded sites in znver4 than in v4.
Validated on Qt 5 (flags all four classes), libstdc++ (identical),
tarsnap and Botan.
Result (`data/cachyos-20261125/regate/`): 556 distinct files profiled
in both builds (the other 39 paths are hard links to profiled compiler
drivers; `hardlinks.tsv`), **547 same-or-stronger, 7 no-twin (kernel
images, qsv, xh, all hand-checked in §3), 2 weaker: Qt 5 (§3b) and
Botan RDRAND64** (inlined `Processor_RNG` copies, hand-checked in §3).
**No new removed gate turned up.** So compile-time targeting removed a
CPUID gate in exactly two CachyOS packages: n2n and Qt 5.

## 5. Debian 13 stock binaries: widths and gating (2026-11-26)

The 20 Debian 13 binaries with RDRAND/RDSEED from the published
artifact (`rdrand-binaries-debian13.tar.gz`, Zenodo v1.0, hash checked),
rescanned with the §3c tools to add operand width and guard class.
Data: `data/debian13-widths-20261126/`; script:
`tools/debian13-widths/run.sh`. 85 sites in all.

| Binaries | Forms | Verdict |
|---|---|---|
| `libstdc++.so.6.0.33`, 12 gcc-14 tools (`cc1`, `cc1plus`, `lto1`, drivers, `collect2`, ...), `apparmor_parser` (14) | RDSEED32 x4, RDRAND32 x1 each (the statically linked `random_device` code) | **Gated.** `libstdcxx_gate.py` PASS on all 14: 2 routines reached only behind a CPUID.7:EBX[18] test, 2 retry tails. |
| `libbotan-2.so.19.19.5` | RDSEED32 x1, RDRAND64 x2 | **Gated** (hand-checked against upstream 2.19.5 source; Debian's four patches in 2.19.5+dfsg-4 don't touch cpuid/ or entropy/). The routine is `Intel_Rdseed::poll` (src/lib/entropy/rdseed/rdseed.cpp): its prologue runs the `CPUID::state()` static-init guard, then `test $0x80000` on the cached feature word and returns 0 if clear. `0x80000` = `CPUID_RDSEED_BIT` (1<<19, cpuid.h), which `cpuid_x86.cpp` sets only from CPUID.7:EBX[18], read at run time with no compile-time shortcut. The loop body matches `read_rdseed`: the inline-asm path (`rdseed %ebx; adc $0`), 512 retries (`mov $0x200`) with `pause`, and a 256-word reserve (`allocate_memory(0x100, 4)`). A value returned with CF=1 is accepted with no zero check, and the poll is credited 0 bits ("used but not trusted"), as in Botan 3 (§3d). `libstdcxx_gate.py` says CHECK only because it recognises the libstdc++ pattern. |
| `libcrypto.so.3`, `ossl-modules/legacy.so` | RDSEED64, RDRAND64 | 64-bit only: not exposed to the defect. |
| `libgcrypt.so.20.5.0`, `libsodium.so.23.3.0` | RDRAND only | Not affected (RDRAND). The `none` guard labels are the cached-CPUID heuristic artifacts already documented in `PREVALENCE.md`. |

So **stock Debian 13 issues no RDSEED16/32 past a CPUID check**:
the defective forms appear only behind a test of the bit, which the
Zen 5 mask clears. This matches `PREVALENCE.md` and supports PLAN
finding 1: distribution exposure comes from compile-time `-march`
targeting (n2n and Qt 5 on CachyOS, §3), not from missing runtime
checks.

## Open from these results

- [x] Check the 96 RDSEED16/32 ELFs (§3b): 92 libstdc++ PASS, 1 lib32
  gated by hand, Botan gated, pyvex out of scope, **Qt 5 gate removed**.
- [x] Qt 5 znver4: confirm the startup-abort path; check
  `QRandomGenerator::system()` handling of zero / failed RDSEED. **No
  abort** in normal apps (lazy detection, only `qtdiag` triggers it);
  RDSEED64 and the RDSEED32 tail run past the mask on ilari; zero
  values pass straight through (§3e).
- [x] Re-examine all ELFs for gating, not just counts (§3c): no new
  removed gates; only Qt 5 and Botan (both known) flagged.
- [x] `rcrypto`: does it call `rmath::rand::DefaultSeed::<u32>`? Only in
  `#[cfg(test)]` modules; the library takes a caller-supplied source (§4b).
- [ ] Optional: scan depth-2 dependents of `devela` (only via optional
  edges) and of the wrapper crates, if reviewers would want it.
- [x] Botan: read the x86 `detect_cpu_features`, and whether
  `Intel_Rdseed` output is mixed or used alone. It's a runtime CPUID read
  with no zero check, credited 0 bits and mixed with OS sources (§3d).
- [x] Qt 6 on a znver4 install. It's Arch's generic 6.12.1, which uses no
  RDRAND/RDSEED; upstream removed both in 6.11.0/6.10.2 (`5a685653b890`,
  `1a6ec63b9b63`). Detection is eager, confirmed (§3f).
- [ ] Optional: which package(s) aborted in the Oct 2025 CachyOS reports
  (was a znver4 `qt6-base` < 6.10.2 shipped then?). CachyOS package
  archive or their issue tracker.
- [x] Debian 13: widths and gating of the archived binaries (§5). All
  RDSEED16/32 sites gated; no stock exposure.
- [x] Fixed `run_all.sh` summary line (reported 595 instead of 96:
  `diff.py` wrote CRLF line endings; regenerated `diff.tsv`).
