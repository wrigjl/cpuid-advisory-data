CachyOS build flags, retrieved 2026-11-26 from github.com/CachyOS/docker-makepkg
at master 9b0259d98e535487de07b44d7e0e7d73b7a6be29 (2025-04-09).

- znver4-makepkg.conf  (docker-makepkg-znver4/makepkg.conf)
    CFLAGS="-march=znver4 -O3 ... -mpclmul"; CXXFLAGS="$CFLAGS ..."
    PACKAGECARCH="x86_64_v4" (why znver4 packages are named *-x86_64_v4).
- znver4-rust.conf     (docker-makepkg-znver4/rust.conf)
    RUSTFLAGS="... -C target-cpu=x86-64-v4 ..."  -- NOT znver4, so Rust
    code in the znver4 repos gets no compile-time rdrand/rdseed features.
- v4-makepkg.conf      (docker-makepkg-v4/makepkg.conf)
    CFLAGS="-march=x86-64-v4 -mtune=generic -O3 ..."; the differential twin.

History: 9b0259d98e53 "znver4: Fix -march used in makepkg.conf" changed
the znver4 CFLAGS from "-march=x86-64-v4 -mtune=generic" to
"-march=znver4". Before 2025-04-09 this container built znver4 C/C++
exactly like v4.

Caveat: this is CachyOS's published build container; nothing here proves
their build servers use it verbatim (.BUILDINFO records no CFLAGS).
Independent evidence that the znver4 C builds define __RDSEED__/__RDRND__:
n2n (RESULTS.md section 3) emits its #ifdef __RDSEED__ path only in znver4,
and Qt 5's qCpuHasFeature(RDSEED) folds to a constant only there (3b/3e).
