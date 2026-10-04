# SOURCE — cube-intt（ML-DSA）

| 项 | 值 |
|----|-----|
| 正向同源 | `ascendc-tests/probe-f204-cube-ntt-author/` |
| 上游包（历史） | `thirdparty/cann-ntt`（本探针不运行时依赖） |
| 参数 | N=256 · q=8380417 · ML-DSA 共用 INTT |
| 本用例 | `ascendc-tests/probe-f204-cube-intt-author/`（自包含） |
| 契约 | `PQC_OPERATION=intt` → `NttTilingData` + `M_mldsa_inverse` → `ProcessDsaTilePipeline` |
