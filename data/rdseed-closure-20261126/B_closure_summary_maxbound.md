# Reverse-dependency closure (upper bound)

Include-optional closure (`kind=normal`, optional deps kept,
dependent resolved to each crate's default version). Counts every
crate that *could* inherit the source if the relevant feature is
enabled. Seeds excluded from their own closure. See
`pipeline/revdep` and PLAN.md section 5.

Corpus: 295947 crates, 356393391514 total downloads.

## Compile-time RDRAND closure (headline)

Seeds (2): rdrand, urng

| Metric | Value |
|---|---:|
| Crates transitively pulling a compile_time source | 226 |
| Crate-count share of corpus | 0.076% |
| Direct dependents (depth 1) | 6 |
| Downloads-weighted share | 0.01% |
| Closure downloads | 28208888 |

## Wrapper-library closure (reported separately)

Seeds (0): 

| Metric | Value |
|---|---:|
| Crates transitively pulling a wrapper | 0 |
| Crate-count share of corpus | 0.000% |
| Direct dependents (depth 1) | 0 |
| Downloads-weighted share | 0.00% |
| Closure downloads | 0 |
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
| sev | 1532620 | 1 |
| tor-llcrypto | 759612 | 1 |
| tor-config | 746539 | 4 |
| tor-rtcompat | 744759 | 3 |
| tor-bytes | 743386 | 2 |
| tor-cert | 743262 | 2 |
| tor-cell | 741941 | 2 |
| tor-netdoc | 740346 | 2 |
| tor-linkspec | 740280 | 2 |
| tor-checkable | 739444 | 2 |
| tor-proto | 738521 | 2 |
| tor-netdir | 737598 | 2 |
| tor-circmgr | 736077 | 3 |
| tor-guardmgr | 735123 | 2 |
| tor-chanmgr | 734217 | 2 |

