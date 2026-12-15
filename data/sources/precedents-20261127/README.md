# Precedents: how CPU defects in optional instructions were mitigated

> **Published artifact:** files below that are absent from this
> directory are not redistributed; their URLs and SHA-256s are in
> `../../../linked-sources.sha256`.

Checked 2026-11-27 for Background Table 1. Each row: what the source
says, where. "Enforced" means the instruction faults, aborts, or is
otherwise unusable after the mitigation, not just unadvertised.

Local copies not redistributed: Intel SDM 325462-091US and AMD APM
(`../../../residual-nondeterminism/refs/`), Arm ARM DDI 0487 M.b
(`../../../residual-nondeterminism/refs/arm_arm.pdf`), AMD PPR 57930
(`~/Documents/phd/refs/57930-A0-PUB_3.00.pdf`).
Kernel files here are from Debian's `linux-source-6.12` 6.12.118-1
(`linux-6.12.118/`). GitHub was rate-limiting and git.kernel.org
showed a bot check, so no master-branch copies this time.

## Intel TSX: hide *and* disable (enforced)

- SDM Vol. 4, Table 2-2 (PDF p. 4732): `IA32_TSX_CTRL` (MSR 122H)
  bit 0 `RTM_DISABLE`: "When set to 1, XBEGIN will always abort with
  EAX code 0"; bit 1 `TSX_CPUID_CLEAR`: CPUID.07H.00H:EBX.RTM[11] and
  HLE[4] report 0.
- Same table: `IA32_TSX_FORCE_ABORT` (MSR 10FH) bit 0
  `RTM_FORCE_ABORT` ("all RTM transactions abort with EAX code 0"),
  bit 1 `TSX_CPUID_CLEAR`. `IA32_MCU_OPT_CTRL` (MSR 123H) bit 1
  `RTM_ALLOW`: "If 0, XBEGIN will always abort" (PDF p. 4733).
- Linux `tsx.c` `tsx_disable()`: sets `TSX_CTRL_RTM_DISABLE` ("Force
  all transactions to immediately abort") and `TSX_CTRL_CPUID_CLEAR`.
  `tsx_async_abort.rst`: `tsx=off` is the default on affected parts.
- Point for the paper: Intel shipped a hide-only bit next to an
  enforcing one and Linux sets both. Enforcement is safe because RTM
  already requires an abort path; RDRAND/RDSEED likewise already have an
  architected failure path (CF=0).

## Intel GDS ("Downfall") without microcode: OS disables AVX (enforced)

- `gather_data_sampling.rst`: without updated microcode,
  `gather_data_sampling=force` or `clearcpuid=avx` "will disable AVX use
  by turning off XSAVE YMM support. However, the processor will still
  enumerate AVX support." (Opt-in; not applied under a hypervisor,
  `bugs.c` lines 822-844.)
- `bugs.c` 839: `setup_clear_cpu_cap(X86_FEATURE_AVX)`.
  `xstate.c` 800-806: an xfeature whose CPUID feature is cleared is
  dropped from `max_features`; `xstate.c` 195/916 write that mask to XCR0
  (`xsetbv`). `xsave_cpuid_features[XFEATURE_YMM] = X86_FEATURE_AVX`.
- SDM Vol. 2 §2.5.1 Table 2-18 (PDF p. 642): VEX-encoded instructions
  raise #UD "If XCR0[2:1] ≠ '11b'". SDM Vol. 1 §14.3 (PDF p. 365):
  applications must check OSXSAVE, XCR0[2:1] and CPUID.AVX.
- Point: the OS has an enforcing lever for AVX (XCR0); for RDRAND/RDSEED
  it has none. The opposite of Zen 5: here CPUID still says AVX and the
  instruction faults; there CPUID says no RDSEED and it runs.

## Intel SRBDS: microcode fix for RDRAND/RDSEED

- SDM Vol. 4 `IA32_MCU_OPT_CTRL` bit 0 `RNGDS_MITG_DIS`: "If 0
  (default), SRBDS mitigation is enabled for RDRAND and RDSEED"
  (PDF p. 4733). Behaviour fixed in microcode; nothing hidden.

## AMD families 15h/16h RDRAND: hide only (advisory)

- Linux `amd.c` `clear_rdrand_cpuid_bit()`, called from
  `init_amd_bd` (15h) and `init_amd_jg` (16h): if CONFIG_PM_SLEEP,
  `msr_clear_bit(MSR_AMD64_CPUID_FN_1, 62)` (MSR 0xc0011004), message
  "BIOS may not properly restore RDRAND after suspend, hiding RDRAND via
  CPUID. Use rdrand=force to reenable."; also notes a hypervisor may not
  support the MSR.
- PPR 57930 MSRC001_1004 bit 62 = RDRAND (documented override; see
  `../manuals-20261126.md`).
- Qt `5839714d98` (2019-09-05, QTBUG-69423,
  `qt-5839714d98-checkRdrndWorks.txt`): "Some AMD CPUs (e.g. AMD
  A4-6250J and AMD Ryzen 3000-series)" return 0xffffffff "even when
  generation was 'successful'". (Whether the A4-6250J is a 15h/16h part
  was not checked; the table does not rely on it.)

## AMD Zen 2 (Ryzen 3000) RDRAND all-ones: software output checks

- Same Qt commit: names Ryzen 3000. Qt's fix is an output test
  (`checkRdrndWorks`, four equal values -> disable RDRAND and RDSEED).
- Linux `rdrand.c` `x86_init_rdrand()`: 8 samples, fewer than 5
  changes -> clears X86_FEATURE_RDRAND and RDSEED *in the kernel's own
  capabilities* ("RDRAND is not reliable on this platform; disabling.").
- systemd (local `../../../residual-nondeterminism/refs/systemd-rdrand-removal.html`):
  removed code that rejected -1 "on some AMD CPUs ... after a
  suspend/resume cycle?"; v251 dropped direct RDRAND use.
- The firmware fix for Zen 2 is widely reported but **not sourced
  here**; the table says only "output checks in software".

## AMD Cyan Skillfish RDSEED and Zen 5 RDSEED: hide only (advisory)

- `../linux-20261126/README.txt`: `init_amd_zen2` (model 47h stepping
  0) and `init_amd_zen5` clear `MSR_AMD64_CPUID_FN_7` bit 18
  (0xc0011002), undocumented in the APM and PPR 57930.

## Arm FEAT_RNG_TRAP (enforceable by design)

- Arm ARM DDI 0487 M.b, D24.2, SCR_EL3 bit [40] TRNDR (PDF p. 9634):
  when 1, "Any attempt to read RNDR or RNDRRS is trapped to EL3"
  (EC 0x18), and ID_AA64ISAR0_EL1.RNDR still reads 0b0001.
  EL3 firmware decides the result.

## RISC-V Zkr `seed` CSR (enforceable by design)

- `riscv-priv-machine.adoc` (riscv/riscv-isa-manual
  23f3bda8611b7a5a75f06037afdc163f16c1439c, 2026-11-27), mseccfg
  `SSEED`/`USEED`: "When `USEED` is 0, access to the `seed` CSR in U-mode
  raises an illegal-instruction exception"; same for `SSEED` in S/HS
  mode; VS/VU get a virtual-instruction exception.

## Not used (couldn't verify)

- Haswell/Broadwell TSX disabled by microcode (2014): no primary source
  in hand. Left out of the table.

## `clearcpuid=` changes only the kernel's view (cited in §2.3)

- `linux-6.12.118/common.c` around line 1575-1660 (`parse_set_clear_cpuid`):
  each named feature goes through `setup_clear_cpu_cap(bit)` and taints
  the kernel (`TAINT_CPU_OUT_OF_SPEC`); no MSR is written. So on AMD as
  on Intel, user-space CPUID still reports the feature. Measured on Intel
  (`../../kiriko-clearcpuid-rdseed-20261126.txt`). AMD-SB-7055 lists
  `clearcpuid=rdseed` as a way to "Mask ... RDSEED from software
  discovery".

## Arm errata workarounds in Linux (added 2026-12-14)

- `arm64-Kconfig-36ae1c45b2ce`: torvalds/linux `arch/arm64/Kconfig` at
  36ae1c45b2cede43ab2fc679b450060bbf119f1b (the commit `linux-arm64-errata`
  cites), fetched from raw.githubusercontent.com.
  - `ARM64_ERRATUM_2658417` (l. 857): "Cortex-A510: 2658417: remove BF16
    support due to incorrect result". Affected A510 r0p0-r1p1 "may
    produce the wrong result for BFMMLA or VMMLA instructions in rare
    circumstances when a pair of A510 CPUs are using shared neon
    hardware"; Linux hides the BF16 HWCAP.
  - `ARM64_ERRATUM_1742098` (l. 619, `depends on COMPAT`): "removes the
    AES hwcap for aarch32 user-space" on Cortex-A57 and A72. "Affected
    parts may corrupt the AES state if an interrupt is taken between a
    pair of AES instructions."
  - Neither entry describes an execution control: both only remove a
    HWCAP. The Kconfig names only 1742098 for both cores; Arm's own
    A72 erratum number (1655431, per PLAN.md) is not in this file.

## Intel missing-#UD errata (added 2026-12-14)

- `intel-682436_042.pdf`: 12th Gen Core (Alder Lake) Specification
  Update, Document Number 682436-042, November 2026.
  <https://cdrdv2-public.intel.com/682436/682436_042.pdf>
- `intel-740518_033.pdf`: 13th/14th Gen Core (Raptor Lake)
  Specification Update, 740518-033, November 2026.
  <https://cdrdv2-public.intel.com/740518/740518_033.pdf>
- ADL004 and RPL005 have identical text; status "No Fix" on every
  listed stepping. Title: "BMI1, BMI2, LZCNT, ADXC, and ADOX
  Instructions May Not Generate an #UD" ("ADXC" is Intel's typo for
  ADCX).
  - Problem: "...may not generate an #UD fault, even though the
    respective CPUID feature flags do not enumerate them as supported
    instructions."
  - Implication: "Software that relies on BMI1, BMI2, LZCNT, ADXC, and
    ADOX instructions to generate an #UD fault, may not work correctly."
  - Workaround: "None identified. Software should check CPUID reported
    instructions availability and not rely on the #UD fault behavior."

## Arm64 ELF hwcaps documentation (added 2026-12-14)

- `linux-v6.12-elf_hwcaps.rst`: torvalds/linux tag `v6.12`,
  `Documentation/arch/arm64/elf_hwcaps.rst`, fetched from
  raw.githubusercontent.com. Cited as `linux-arm64-hwcaps`.
  - Lines 32-34: "Where software relies on a feature described by a
    hwcap, it should check the relevant hwcap flag to verify that the
    feature is present before attempting to make use of the feature."
  - Lines 36-39: "Features cannot be probed reliably through other
    means. When a feature is not available, attempting to use it may
    result in unpredictable behaviour, and is not guaranteed to result
    in any reliable indication that the feature is unavailable, such as
    a SIGILL."
  - Same wording as the current docs.kernel.org page (subagent read,
    2026-12-14).
