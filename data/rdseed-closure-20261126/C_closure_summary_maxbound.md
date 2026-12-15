# Reverse-dependency closure (upper bound)

Include-optional closure (`kind=normal`, optional deps kept,
dependent resolved to each crate's default version). Counts every
crate that *could* inherit the source if the relevant feature is
enabled. Seeds excluded from their own closure. See
`pipeline/revdep` and PLAN.md section 5.

Corpus: 295947 crates, 356393391514 total downloads.

## Compile-time RDRAND closure (headline)

Seeds (0): 

| Metric | Value |
|---|---:|
| Crates transitively pulling a compile_time source | 0 |
| Crate-count share of corpus | 0.000% |
| Direct dependents (depth 1) | 0 |
| Downloads-weighted share | 0.00% |
| Closure downloads | 0 |

## Wrapper-library closure (reported separately)

Seeds (5): irox-arch-x86-64, x86, safe_arch, typed_arch, vektor

| Metric | Value |
|---|---:|
| Crates transitively pulling a wrapper | 210131 |
| Crate-count share of corpus | 71.003% |
| Direct dependents (depth 1) | 52 |
| Downloads-weighted share | 46.92% |
| Closure downloads | 167206899040 |
| Crates in both closures | 0 |

## Special-case direct dependents

Direct (depth-1) dependent counts for the crates PLAN section 5 tracks.

| Crate | In corpus | Direct dependents |
|---|---|---:|
| getrandom | yes | 3150 |
| ring | yes | 1356 |
| rand | yes | 23112 |
| rand_core | yes | 1953 |
| aws-lc-rs | yes | 267 |

## Top compile_time-closure crates by downloads

| Crate | Downloads | Depth |
|---|---:|---:|

