# Reverse-dependency closure (lower bound)

Default-linked closure (`kind=normal`, `optional=false`, dependent
resolved to each crate's default version). Seeds excluded from their
own closure. See `pipeline/revdep` and PLAN.md section 5.

Corpus: 295947 crates, 356393391514 total downloads.

## Compile-time RDRAND closure (headline)

Seeds (2): rdrand, urng

| Metric | Value |
|---|---:|
| Crates transitively pulling a compile_time source | 74 |
| Crate-count share of corpus | 0.025% |
| Direct dependents (depth 1) | 5 |
| Downloads-weighted share | 0.00% |
| Closure downloads | 15412205 |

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
| getrandom | yes | 2622 |
| ring | yes | 1103 |
| rand | yes | 21303 |
| rand_core | yes | 1713 |
| aws-lc-rs | yes | 143 |

## Top compile_time-closure crates by downloads

| Crate | Downloads | Depth |
|---|---:|---:|
| tor-llcrypto | 759612 | 1 |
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
| tor-dirclient | 732687 | 2 |
| tor-consdiff | 723430 | 2 |
| arti-client | 712076 | 2 |
| tor-dirmgr | 708182 | 2 |

