Qt 6 on a CachyOS znver4 install, 2026-11-26

Where qt6-base comes from
- Not in any cachyos-{,core-,extra-}{znver4,v4} repo in snapshot-20261125.
- CachyOS's install-znver4-repo.awk (cachyos-repo.tar.xz from
  mirror.cachyos.org, sha256 in repo-order.txt) puts [cachyos-znver4],
  [cachyos-core-znver4], [cachyos-extra-znver4], [cachyos] ahead of Arch's
  repos. [cachyos] (x86_64 db fetched 2026-11-26) has no qt6-base.
- So pacman resolves qt6-base to Arch [extra]: qt6-base-6.12.1-1-x86_64
  (generic x86-64 build), sha256
  c99678eca48c76fa9660ab7e438d1c1cb1a20c50029ab6a599d7abaa33bb17b6
  (matches the extra.db %SHA256SUM%; arch-extra-qt6-base-desc.txt).
  libQt6Core.so.6.12.1 sha256 7c82db72df606c8d125088a482b844233f7da72b153d6b3366ab5e2e5a2bbe8d.

Static
- objdump over all 91 ELFs in the package: 0 rdrand, 0 rdseed.
- Source v6.12.1 (qt/qtbase 5af1a37e31a8): qRandomCpu is gone;
  QRandomGenerator::SystemGenerator::generate uses only fillBuffer
  (getrandom); RDRND/RDSEED are absent from _compilerCpuFeatures
  (qsimd_x86_p.h). qDetectCpuFeatures still runs eagerly
  (Q_DECL_INIT_PRIORITY(01) QSimdInitializer) and still aborts on a
  missing compile-time feature, but RDSEED can no longer be one.
- The change: Thiago Macieira, qtbase 5a685653b890 "QRandomGenerator:
  remove direct use of HW instructions" and 1a6ec63b9b63 "qsimd/x86:
  Remove detection of RDRND and RDSEED" (the latter cites the CachyOS
  LKML report), both 2025-11-07, reviewed by Jason A. Donenfeld. In
  v6.11.0 and, via the 6.10 picks 29d68f23cb/b37af64227, v6.10.2
  (2026-01-29); not in v6.10.1. Pick-to also names 6.8 and 6.5 (LTS).
  Not applied to Qt 5.15 (see ../qt5-znver4-20261126/).
  Commit messages: qtbase-commits.txt.

Run on ilari (RDSEED masked; /proc/cpuinfo has no rdseed), docker
archlinux:latest, pacman -U the verified package, ../../tools/qt6/qt6rng.cpp:
  qt6-base 6.12.1-1
  mode=bare qt_cpu_features=0x800000001ebfffff words: 1839e4a9 60a62e7d 176d07d0 34fc5046 272e9555
    getrandom(BUF, 16, GRND_NONBLOCK) = 16     <- glibc
    getrandom(BUF, 8, GRND_NONBLOCK) = 8       <- glibc
    getrandom(BUF, 20, 0) = 20                 <- QRandomGenerator::system()
  mode=app  qt_cpu_features=0x800000001ebfffff words: c75eb793 47dfd416 37a3debc f2ff378c a9f6dec4
    (same three getrandom calls)
  Bit 63 (SimdInitialized) set even in bare mode: detection ran at load
  and did not abort.

The original report: ../sources/lkml-cachyos-report.mbox (lore thread of
9a27f2e6-4f62-45a6-a527-c09983b8dce4@cachyos.org, Peter Jung, 2025-11-03:
"-march=znver5", users "can not get properly into the graphical
interface"; names no package). The Qt attribution is Snowhill's reply in
../sources/lkml-price-v2-thread.mbox.
