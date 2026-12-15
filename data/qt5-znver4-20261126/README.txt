Qt 5 (CachyOS cachyos-extra-znver4) on a masked Zen 5, 2026-11-26

Package: qt5-base-5.15.19+kde+r97-1.1-x86_64_v4.pkg.tar.zst (snapshot 2026-11-25)
  sha256 0a3fb78347038da2bf44ed002585b54e100842f18682c0bf7779f60975936697
  libQt5Core.so.5.15.19 sha256 1d238a231b0931b8782dc2c5edcc6891f16ebe5ac61b645146772b55f583d208
  (v4 twin, cachyos-extra-v4, same version: libQt5Core.so.5.15.19 sha256
  8ecab493ba163e8aef25b315783dde51623b6a7637e3ed59b12d1f26c98cdca3)
Fig. 1(a-b) addresses: fig1-objdump.txt (objdump 2.44 -M suffix, 2026-12-14).
  objdump prints `rdseed %rdx`/`%edx`; the paper adds q/l width suffixes.
Source: invent.kde.org/qt/qt/qtbase kde/5.15 @ 46aa5835798404f6608c9c3b881819ee10c5d351
  (git describe: v5.15.19-lts-lgpl-97-g46aa583579 = +kde+r97)
Host: ilari (Zen 5 9955HX, microcode 0xb404024, Debian 6.12.86+deb13-amd64);
  /proc/cpuinfo shows rdrand but not rdseed (kernel MSR mask).
Container: docker archlinux:latest (digest sha256:375a401bb3c6376b37f40b6dfa25067db37ec78d0b7af67ae6315f43a0184a9d),
  pacman Architecture = x86_64 x86_64_v4, pacman -U the znver4 package.
Test programs: ../../tools/qt5-znver4/qt5rng.cpp, qt5ops.cpp (g++ -O1 -march=x86-64).

1. QRandomGenerator::system()->fillRange(buf, 5)  (2x RDSEED64 + RDSEED32 tail)
   mode=bare qt_cpu_features=0x0 words: 1465d6f5 95aa6e22 f83f772e 82ef6c97 87a6f30e
   mode=app  qt_cpu_features=0x0 words: 98a8c544 02a9c47c bd54881e 31218961 96517d31
   (app = after constructing QCoreApplication). No abort; exit 0.
   strace -e getrandom,openat: only glibc's getrandom(16) and getrandom(8);
   no 20-byte getrandom and no /dev/urandom open -> the words are RDSEED output.

2. qt5ops: QCoreApplication, QString toUtf8/fromUtf8/fromLatin1/indexOf/==,
   QUrl::toString, QProcessEnvironment, QSettings, QJsonDocument::fromJson,
   QDateTime::toString, QDir::entryList -> qt_cpu_features stays 0x0 after each.

3. Static: in znver4 libQt5Core, qDetectCpuFeatures (0x140050) has one caller,
   efd2e, via GOT 0x59b0d8, in the puts/exit/printf dump reached when
   libQt5Core.so is executed directly (qDumpCPUFeatures). qt_cpu_features
   (GOT 0x599458) is read only there and in qDetectCpuFeatures. No other ELF
   in qt5-base relocates either symbol.
   qt5imports.tsv: all 286 znver4 packages that (transitively) depend on
   qt5-base (qt5deps.tsv); the only ELF importing either symbol is
   qt5-tools usr/bin/qtdiag.

4. qtdiag (qt5-tools-5.15.19+kde+r3-2.1, znver4), QT_QPA_PLATFORM=offscreen:
   Incompatible processor. This Qt build requires the following features:
       rdseed
   exit=134 (SIGABRT)
