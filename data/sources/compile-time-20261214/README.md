# Excavator RDRAND / compile-time targeting sources (2026-12-14)

> **Published artifact:** files below that are absent from this
> directory are not redistributed; their URLs and SHA-256s are in
> `../../../linked-sources.sha256`.

Retrieved 2026-12-14 for the Sect. 7 "Compile-time targeting" paragraph.

- `gcc-bugs-8821xx.html`, `gcc-bugs-8822xx.html`: every gcc-bugs list
  message for GCC PR116854 (Bugzilla itself is behind a bot check).
  `thread-index.txt` lists them (all 2024-09; none in later months
  through 2026-12). `thread.txt` is the extracted plain text.
  - Filed 2024-09-26: "GCC incorrectly assumes all CPUs where
    -march=native resolves to -march=bdver4 will have RDRND support".
  - #2 Pinski: RESOLVED INVALID (bdver4 has RDRND; Linux disables it
    after buggy-BIOS resume, commit c49a0a80137c).
  - #5, #17 Macieira: `-march=native` did *not* define `__RDRND__`;
    the Gentoo crash was Qt's `__haswell__` macro vs. CpuArchHaswell
    mismatch over `__RDRND__`. This bug is about `-march=bdver4`
    implying RDRND, which would make QRandomGenerator use it unchecked.
  - #9 Bizjak: REOPENED 2024-09-27. #11 Bizjak: SUSPENDED until AMD
    confirms SKUs ship without RDRAND; workaround
    `-march=bdver4 -mno-rdrnd`.
  - #15 AMD (Ganesh): RDRAND supported on 15h models 60h-6Fh, but only
    the kernel's CPUID bits can be relied on.
  - #16 Bizjak quotes the Linux commit message (below).
  - #18 Macieira: Qt's `checkRdrndWorks()` is bypassed if `__RDRND__`
    is defined by the compiler.
- `qtbug-129193.json`, `qtbug-129193-comments.json`: Jira REST export.
  "Qt compiled with gcc 13 and -march=bdver4/-mtune=bdver4 causes
  segfaults in tests, downstream applications". Created 2024-09-22,
  Closed/Fixed 2024-09-25, fix versions 6.5.11, 6.8.1, 6.9.0 FF; fix
  Gerrit 593073 (Change-Id Ia427a9e5...). Reporter's machine: AMD
  FX-9800P, Gentoo kernel 6.6.47; its `/proc/cpuinfo` flags lack
  `rdrand`. Macieira (2024-09-24) asks the reporter to file the GCC bug.
- `linux-c49a0a80137c.patch`: Tom Lendacky (AMD), 2019-08-19,
  "x86/CPU/AMD: Clear RDRAND CPUID bit on AMD family 15h/16h". Message:
  "Note, that clearing the RDRAND CPUID bit does not prevent a processor
  that normally supports the RDRAND instruction from executing it. So
  any code that determined the support based on family and model won't
  #UD."
