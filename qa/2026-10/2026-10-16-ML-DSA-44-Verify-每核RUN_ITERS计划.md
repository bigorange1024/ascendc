# 2026-10-16 — ML-DSA · 每核多用例（RUN_ITERS）

关键字：**44+65+87** · **RUN_ITERS** · 每核串行多用例 · CANNLab 910B3 · 各 **18/18 PASS**（共 54/54）

## 目的

表6 是每核 R=1。本次扫 **R>1**：一次 launch 内每 AIV 串行多份完整算子，看吞吐是否平台、R 取多大够用。

说明：R = 核内串行（KeyGen 每轮换 seed；Sign 每轮换 rnd；Verify 同输入循环）。与 SLH `BATCH_INST`（独立 I/O 槽）同形不同槽。

## 元数据

| 项 | 值 |
|----|-----|
| 主机 | CANNLab Ascend910B3 · `ASCEND_DEVICE_ID=0`（44/65：`100.92.105.79`；87：`cannlab-npu-1` / `100.116.147.104`） |
| tip | 44/65 见各 stamp · 87 lean `bcd8cd62`（契约 `499ec736`） |
| stamp | 44 Ver `…T033051Z` · 44 KG/Sign `…T034544Z` · 65 `…T035755Z` · 87 `mldsa87_ops_run_iters_20261016T054151Z` |
| 脚本 | `mldsa_ops_run_iters_lean.sh`（`PS_LIST`） |
| 原始 TSV | [`44-ver`](artifacts-mldsa44-verify-run-iters-results.tsv) · [`44-ops`](artifacts-mldsa44-ops-run-iters-results.tsv) · [`65`](artifacts-mldsa65-ops-run-iters-results.tsv) · [`87`](artifacts-mldsa87-ops-run-iters-results.tsv) |

对照表6（R=1 · N=40 AIV）：44 KG **50928** / Sign **12658** / Ver **40664**；65 KG **29745** / Sign **18932** / Ver **25160**；87 KG **18630** / Sign **12753** / Ver **16491**。

## N=40 总表（R=2 / 8 / 32 ops/s）

| ps | op | R=2 | R=8 | R=32 | 表6 R=1 | 读数 |
|---:|----|----:|----:|-----:|--------:|------|
| 44 | keygen | 52155 | 53663 | **53926** | 50928 | ~+6%，R=8 平台 |
| 44 | sign | 4135 | 4989 | **7165** | 12658 | 多 rnd 平均 κ |
| 44 | verify | 41521 | 42145 | **42271** | 40664 | ~+4%，R=8 平台 |
| 65 | keygen | 30143 | 30441 | **30506** | 29745 | ~+3%，R=8 平台 |
| 65 | sign | 2277 | 2852 | **4352** | 18932 | 多 rnd 平均 κ |
| 65 | verify | 25397 | 25562 | **25615** | 25160 | ~+2%，R=8 平台 |
| 87 | keygen | 18374 | 18487 | **18521** | 18630 | ≈表6，R=8 平台 |
| 87 | sign | 2591 | 2591 | **3008** | 12753 | 多 rnd 平均 κ |
| 87 | verify | 16850 | 16912 | **16955** | 16491 | ~+3%，R=8 平台 |

## ML-DSA-87 全矩阵（18/18 PASS · stamp `…T054151Z`）

| op | N | R | ΣTD (µs) | ops/s |
|----|--:|--:|---------:|------:|
| keygen | 8 | 2 | 4337.640 | 3689 |
| keygen | 8 | 8 | 17296.280 | 3700 |
| keygen | 8 | 32 | 68929.300 | 3714 |
| keygen | 40 | 2 | 4354.080 | 18374 |
| keygen | 40 | 8 | 17309.080 | 18487 |
| keygen | 40 | 32 | 69110.120 | **18521** |
| sign | 8 | 2 | 42429.620 | 377 |
| sign | 8 | 8 | 110538.340 | 579 |
| sign | 8 | 32 | 367938.820 | 696 |
| sign | 40 | 2 | 30876.540 | 2591 |
| sign | 40 | 8 | 123502.620 | 2591 |
| sign | 40 | 32 | 425464.560 | **3008** |
| verify | 8 | 2 | 4737.820 | 3377 |
| verify | 8 | 8 | 18884.180 | 3389 |
| verify | 8 | 32 | 75415.680 | 3395 |
| verify | 40 | 2 | 4747.700 | 16850 |
| verify | 40 | 8 | 18921.680 | 16912 |
| verify | 40 | 32 | 75495.200 | **16955** |

## 读数

- **KeyGen / Verify（44/65/87）**：阶段 0 串行多用例主要摊 launch；**R=8 已平台**，再加大 R 收益很小。  
- **Sign**：`RUN_ITERS>1` 换 rnd → κ 均值更接近真实负载；ops/s **低于**表6 单 ACVP 向量属预期，吞吐口径用 **R≥8（更好 32）**。  
- 87 契约此前缺失，已移植后 NPU 扫齐；核间无同步。

## 复现

```bash
PS_LIST="87" NS="8 40" RS="2 8 32" OPS="keygen sign verify" ROOT=/mnt/workspace/ascendc \
  bash scripts/hidevlab/mldsa_ops_run_iters_lean.sh
```

## 收束 · 关机（2026-10-16）

| 项 | 值 |
|----|-----|
| 用户 | 实验结束，**CANNLab 关机** |
| 矩阵 | 44/65/87 × KG/Sign/Ver × N∈{8,40} × R∈{2,8,32} = **54/54 PASS** |
| 分支 tip | `255135f9`（含 87 lean 结果）· PR #31 |
| Agent | **未**挂 keepalive；下次上机需重新 bootstrap + `which_npu.sh` 选机 |
