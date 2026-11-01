> **作废对照（2026-11-02）**：本篇 HiDevLab 机为 **910B2**；µs **不入**性能表。政策与重测见 [`2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md`](2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md)。

# 2026-11-01 · FIPS204 ML-DSA 分片 · T_pipe N=4/8/16 扫点

关键字：**dsa-shard** · **T_pipe** · N=**4/8/16** · Ascend**910B2** · **18/18**（本轮 N=4/8）+ 既有 N=16

## 环境

- HiDevLab 910B2 · `RUN_BASELINE=0 SKIP_LEAN=1 NS_SHARD="4 8"`
- 产物：`/workspace/user_data/mldsa_shard_tpipe_n48_20261101T1442Z`
- N=16：同日 [`…分片-NPU-T_pipe.md`](2026-11-01-FIPS204-MLDSA-分片-NPU-T_pipe.md)
- 汇总：`/opt/cursor/artifacts/mldsa-ashard-npu-tpipe-n48/sweep.tsv`

## T_pipe (µs)

| ps | op | N=4 | N=8 | N=16 |
|---:|----|----:|----:|-----:|
| 44 | KeyGen | 925 | 927 | **849** |
| 65 | KeyGen | 1148 | 996 | **923** |
| 87 | KeyGen | 1385 | 1167 | **1064** |
| 44 | Sign | 2905 | 2865 | **2855** |
| 65 | Sign | 2290 | 2130 | **2127** |
| 87 | Sign | 2901 | 2723 | **2696** |
| 44 | Verify | 1333 | 1297 | **1284** |
| 65 | Verify | 1827 | 1679 | **1637** |
| 87 | Verify | 2287 | 2119 | **2024** |

## 结论

- 三算子均在 **N=16 最优或并列最优**（相对 4/8）。
- KeyGen 对 N 最敏感；Sign/Verify 4→16 仍有改进但幅度小于 KeyGen。
- 推荐档维持：**N=16**（与 SIM 最优档一致）。
