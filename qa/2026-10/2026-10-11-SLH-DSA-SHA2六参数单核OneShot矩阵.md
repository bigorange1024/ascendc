# 2026-10-11 — SLH-DSA-SHA2 六参数组 · 单核单用例 / Batch OneShot 矩阵

关键字：**6 参数** · **统一 batch=35** · **单核 1 AIV** · HashF（ADRSc + state_seeded）· **先正确性后 ticks** · CPU+SIM 全 PASS · **NPU lean 已采**（另文）

## 最佳实现（单核 · 本探针）

| 模式 | 实现 | AIV | batch |
|------|------|----:|------:|
| **单用例** | `Fips205Sha2::HashF`（SHA-256 + ADRSc + seeded）×1 | **1** | **1** |
| **Batch** | 同上引擎对 N 条串行循环 | **1** | **35**（六组统一） |

形参：`PK.seed[n] ‖ ADRS[32] ‖ M1[n]` → `Trunc_n(SHA-256(PK.seed ‖ 0*(64−n) ‖ ADRSc ‖ M1))`  
（全参数组 **F/PRF 均 SHA-256**；与 SHAKE Bridge 的「整段 SHAKE」不同。）

探针：`ascendc-tests/probe-f205-slhdsa-sha2-hash-batch`  
端到端 SLH：`probe-f205-slhdsa-sha2-device`（另文）

`batch=35` 理由同 SHAKE：对齐 n=16 的 WOTS `len=35`，六组统一便于对照。

## 正确性

| 环境 | 单用例 batch=1 | Batch batch=35 | Golden |
|------|:--------------:|:--------------:|--------|
| CPU | 六组 **PASS** | 六组 **PASS** | **liboqs** `h_f` + hashlib 辅证 |
| SIM | 六组 **PASS** | 六组 **PASS** | 设备自检（嵌入 liboqs）+ Host 复核 |
| NPU | 六组 **PASS** | 六组 **PASS** | 同上（见 vs-liboqs 专文） |

## SIM Total tick（权威）

| 参数组 | n | 单用例 batch=1 | Batch batch=35 |
|--------|--:|---------------:|---------------:|
| SHA2-128s | 16 | **14563** | **395531** |
| SHA2-128f | 16 | **14686** | **395538** |
| SHA2-192s | 24 | **19773** | **522048** |
| SHA2-192f | 24 | **19841** | **522087** |
| SHA2-256s | 32 | **26550** | **746601** |
| SHA2-256f | 32 | **26483** | **746591** |

- 指标：CAModel Ascend910B4 **Total tick**（非 wall_sec）。  
- 用核：**1 AIV**。  
- TSV：[`artifacts-sha2-six-param-oneshot-summary.tsv`](artifacts-sha2-six-param-oneshot-summary.tsv)  
- 复现：`bash ascendc-tests/probe-f205-slhdsa-sha2-hash-batch/scripts/run_six_param_oneshot_matrix.sh`

## 读数备注

1. s/f 成对 tick 接近（Bridge 只依赖 n）。  
2. n↑ → tick↑（消息更长：n+32+n，且 seeded 首块仍 64B）。  
3. Batch≈35×单条量级（含固定开销，非严格线性）。  
4. 对照 SHAKE Bridge OneShot（128×35 ≈195k）：SHA2 HashF 同宽约 **396k**（SHA-256 压缩路径不同，不可直接比「谁更快」作交付结论；本表仅记 SHA2 自身矩阵）。

## NPU ΣTD

已采：[`2026-10-11-SLH-DSA-SHA2-HashF-NPU-lean矩阵.md`](2026-10-11-SLH-DSA-SHA2-HashF-NPU-lean矩阵.md) · stamp `sha2_hash_batch_npu_lean_20261011T035835Z` · **12/12 PASS**（ΣTD 禁 wall_sec）。

## 未做

- `probe-f205-slhdsa-sha2-device` 端到端 NPU lean  
- WOTS/FORS 挂批砖（可按 SHAKE E2/E4 后续加）  
- 未 commit / 未 push
