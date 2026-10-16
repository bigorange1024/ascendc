# 2026-10-16 — ML-DSA-44 · 每核多用例（RUN_ITERS）

关键字：**KeyGen/Sign/Verify-44** · **RUN_ITERS** · 每核串行多用例 · CANNLab 910B3 · Verify **6/6** · KeyGen+Sign **12/12**

## 目的

表6 是每核 R=1。本次扫 **R>1**：一次 launch 内每 AIV 串行多份完整算子，看吞吐是否平台、R 取多大够用。

说明：R = 核内串行（KeyGen 每轮换 seed；Sign 每轮换 rnd；Verify 同输入循环）。与 SLH `BATCH_INST`（独立 I/O 槽）同形不同槽。

## 元数据

| 项 | 值 |
|----|-----|
| 主机 | CANNLab Ascend910B3 · `ASCEND_DEVICE_ID=0` · `ts_ip=100.92.105.79` |
| tip | Verify `e7f08c89` · KeyGen/Sign `54f32fd3` |
| stamp | Verify `…T033051Z` · KeyGen/Sign `mldsa44_ops_run_iters_20261016T034544Z` |
| 脚本 | `scripts/hidevlab/mldsa44_verify_run_iters_lean.sh` · `mldsa44_ops_run_iters_lean.sh` |
| 原始 TSV | [`artifacts-mldsa44-verify-run-iters-results.tsv`](artifacts-mldsa44-verify-run-iters-results.tsv) · [`artifacts-mldsa44-ops-run-iters-results.tsv`](artifacts-mldsa44-ops-run-iters-results.tsv) |

对照表6（R=1 · N=40 AIV）：KeyGen **50928** · Sign **12658** · Verify **40664** ops/s。

## Verify（先跑 · 6/6 PASS）

| N | R | ΣTD (µs) | ≈ΣTD/R | ops/s |
|--:|--:|---------:|-------:|------:|
| 8 | 2 | 1922.720 | 961 | 8322 |
| 8 | 8 | 7586.860 | 948 | 8436 |
| 8 | 32 | 30307.180 | 947 | 8447 |
| 40 | 2 | 1926.740 | 963 | 41521 |
| 40 | 8 | 7592.780 | 949 | 42145 |
| 40 | 32 | 30280.680 | 946 | **42271** |

## KeyGen（12 格中的 6 · PASS）

| N | R | ΣTD (µs) | ≈ΣTD/R | ops/s |
|--:|--:|---------:|-------:|------:|
| 8 | 2 | 1521.900 | 761 | 10513 |
| 8 | 8 | 5959.500 | 745 | 10739 |
| 8 | 32 | 23709.920 | 741 | 10797 |
| 40 | 2 | 1533.880 | 767 | 52155 |
| 40 | 8 | 5963.140 | 745 | 53663 |
| 40 | 32 | 23736.200 | 742 | **53926** |

## Sign（12 格中的 6 · PASS）

| N | R | ΣTD (µs) | ≈ΣTD/R | ops/s |
|--:|--:|---------:|-------:|------:|
| 8 | 2 | 14180.060 | 7090 | 1128 |
| 8 | 8 | 47832.320 | 5979 | 1338 |
| 8 | 32 | 170834.820 | 5339 | 1499 |
| 40 | 2 | 19347.560 | 9674 | 4135 |
| 40 | 8 | 64139.100 | 8017 | 4989 |
| 40 | 32 | 178657.500 | 5583 | **7165** |

## 读数

| 算子 | 相对表6（N=40 R=1） | R 怎么取 |
|------|---------------------|----------|
| **Verify** | R=32 → 42271（约 **+4%**） | **R=8 已平台** |
| **KeyGen** | R=32 → 53926（约 **+6%**） | **R=8 已平台** |
| **Sign** | R=32 → 7165（**低于**表6 12658） | 仍随 R 升；拒采 κ 被多 rnd 平均，单次 ACVP（表6）偏轻；**测吞吐应用 R≥8（更好 R=32）** |

- KeyGen/Verify：阶段 0 串行多用例只摊 launch，**不是**算力加速；R=8 够。  
- Sign：`RUN_ITERS>1` 换 rnd → κ 均值更接近真实负载；表6 单向量不能当平均吞吐。满核 ops/s 随 R 升是固定开销 + κ 平均，不是跨槽批。  
- 核间无同步；ΣTD 由最慢核决定。

## 复现

```bash
NS="8 40" RS="2 8 32" OPS="keygen sign verify" ROOT=/mnt/workspace/ascendc \
  bash scripts/hidevlab/mldsa44_ops_run_iters_lean.sh
```
