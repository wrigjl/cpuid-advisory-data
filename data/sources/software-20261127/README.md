# Sources for Section 4 (software that skips the check), 2026-11-27

> **Published artifact:** files below that are absent from this
> directory are not redistributed; their URLs and SHA-256s are in
> `../../../linked-sources.sha256`.

- `rust-std_detect-macros.rs`, `rust-std_detect-arch-x86.rs`:
  rust-lang/rust `main` at b61bfe5f22374c5570299aee056c23ad9acc81ff
  (2026-11-27); macros.rs last changed 5f7505ca8e6b (2026-10-27).
  `is_x86_feature_detected!` expands to
  `cfg!(target_feature = ...) || __is_feature_detected::...()`
  ("Emit `true` if enabled at compile time", macros.rs line 10-12), and
  `rdseed`/`rdrand` use that default arm (x86.rs lines 130-133), so a
  `+rdseed` build (`-C target-cpu=znver4`, `native`) folds the check.
- `qt5-qrandom-doc-excerpt.txt`: Qt 5.15 (KDE branch, the CachyOS
  package's source) `QRandomGenerator` documentation in
  `src/corelib/global/qrandom.cpp`: `system()` is "cryptographically-safe
  on all systems that Qt runs on" and "will use hardware facilities to
  generate random numbers where available".
- Everything else in Section 4 is in `RESULTS.md` §3-5 and the data
  directories it names (`cachyos-20261125/`, `qt5-znver4-20261126/`,
  `qt6-20261126/`, `rdseed-closure-20261126/`,
  `debian13-widths-20261126/`).
- `gcc-14.2.0-libstdcxx-random.cc.html`: GitHub page for
  `libstdc++-v3/src/c++11/random.cc` at `releases/gcc-14.2.0` (copied
  from `../residual-nondeterminism/refs/`). In `random_device::_M_init`,
  token `"default"` sets `which = any`, and the first source tried is
  `rdseed` (after `rand_s`, Windows only): if CPUID.7:EBX[18] is set it
  installs `__x86_rdseed_rdrand` / `__x86_rdseed`, which call
  `__builtin_ia32_rdseed_si_step` (32-bit RDSEED, 100 retries, no value
  check). So a default `std::random_device()` on x86 with RDSEED visible
  draws 32-bit RDSEED.
- Qt 5 `QRandomGenerator::generate()` (`qrandom.h`) is `fillRange(&ret, 1)`;
  `qt_random_rdseed` (`qsimd.cpp` 620-641) fills whole 64-bit words with
  RDSEED64 and an odd final 32-bit word with `_rdseed32_step`, so a single
  32-bit draw from `system()` is one RDSEED32.
- `systemd-ffa047a-rdrand-removal.html` and `systemd-news-rdrand.txt`
  (copied from `../residual-nondeterminism/refs/`): systemd commit
  ffa047a03e4c "random-util: remove RDRAND usage" (removed code includes
  the check that rejected -1 "on some AMD CPUs"), and NEWS v240/v247/v251
  (v251: "systemd's direct usage of RDRAND has been removed").
