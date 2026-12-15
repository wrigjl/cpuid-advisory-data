# Reverse-dependency closure (lower bound)

Default-linked closure (`kind=normal`, `optional=false`, dependent
resolved to each crate's default version). Seeds excluded from their
own closure. See `pipeline/revdep` and PLAN.md section 5.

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
| Crates transitively pulling a wrapper | 1588 |
| Crate-count share of corpus | 0.537% |
| Direct dependents (depth 1) | 47 |
| Downloads-weighted share | 0.04% |
| Closure downloads | 150368856 |
| Crates in both closures | 0 |

## Special-case direct dependents

Direct (depth-1) dependent counts for the crates PLAN section 5 tracks.

| Crate | In corpus | Direct dependents |
|---|---|---:|
| getrandom | yes | 2622 |
| ring | yes | 1103 |
| rand | yes | 21303 |
| rand_core | yes | 1713 |
| aws-lc-rs | yes | 143 |

## Top compile_time-closure crates by downloads

| Crate | Downloads | Depth |
|---|---:|---:|

