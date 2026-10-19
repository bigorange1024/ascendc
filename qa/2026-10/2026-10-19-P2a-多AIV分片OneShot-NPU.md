# 2026-10-19 · P2a 多 AIV 分片 OneShot · NPU

## 命题

吞吐 KPI = **HashF/s**；WOTS 同一步模型：`batch=35` 路独立短 SHAKE，按 AIV stride 分片。

| 项 | 值 |
|----|-----|
| 探针 | `probe-f205-slhdsa-shake-hash-batch` · `bridge_oneshot_shard` |
| 机 | CANNLab Ascend910B3 |
| 主 stamp | `p2a_oneshot_shard_npu_20261019T115717Z` · tip `4b86591c` |
| 口径 | ΣTD ← msprof Task Duration；HashF/s = 35/(ΣTD×1e-6)；η=ΣTD(N1)/ΣTD(N)；**禁 wall** |

## 根因链（SIM 与 NPU 同病）

| # | 现象 | 根因 | 修复 |
|---|------|------|------|
| 1 | 仅 1/N 槽为 1（位置似随机） | 标量 `__gm__` 写 corePass | `WriteCorePassSlot32`（32B DataCopy） |
| 2 | NPU 编不过 | 核内调 host `PassSlotOffset` | 内联 `kTilingHdrBytes+bid*stride` |
| 3 | `1 0 1 0 1` | AIV_ONLY 下 `GetSubBlockIdx()!=0` 误 return | **删除** subBlock 过滤 |
| 4 | N=40 corePass 只印 20 个 1 | `kMaxCores=20` Host 假绿 | **`kMaxCores→40`**（tip `e8ad25d8`；hi-N 复测见下） |

## 正确性闸门

| MI | corePass | 结果 |
|---:|----------|------|
| 1 | `1` | **PASS** |
| 5 | `1 1 1 1 1` | **PASS** |
| 7 | `1 1 1 1 1 1 1` | **PASS** |

（gate stamp `p2a_gate_20261019T115642Z`）

## lean ΣTD 矩阵（shared batch=35 · 128f）

| tag | N | corr | ΣTD (µs) | η | HashF/s |
|-----|--:|------|---------:|--:|--------:|
| oneshot_n1（对照） | 1 | PASS | 97.420 | — | 359269 |
| shard_n1 | 1 | PASS | 97.560 | 1.000 | 358754 |
| shard_n2 | 2 | PASS | 54.360 | 1.795 | 643856 |
| shard_n4 | 4 | PASS | 31.200 | 3.127 | 1121795 |
| shard_n5 | 5 | PASS | 26.880 | 3.629 | 1302083 |
| shard_n7 | 7 | PASS | 21.800 | **4.475** | **1605505** |
| shard_n8 | 8 | PASS | 23.800 | 4.099 | 1470588 |
| shard_n10 | 10 | PASS | 21.860 | 4.463 | 1601098 |
| shard_n20 | 20 | PASS | 25.960 | 3.758 | 1348228 |
| shard_n40† | 40 | — | — | — | — |

† 主矩阵时 `kMaxCores=20` → N=40 假绿；下表为 tip `e8ad25d8`（kMaxCores=40）复测。

### hi-N 复测（`kMaxCores=40` · stamp `p2a_shard_hiN_20261019T120556Z`）

| tag | N | corr | ΣTD (µs) | HashF/s | corePass 宽 |
|-----|--:|------|---------:|--------:|------------:|
| shard_n20 | 20 | PASS | 23.800 | 1470588 | 20 |
| shard_n35 | 35 | PASS | 21.740 | **1609936** | 35 |
| shard_n40 | 40 | PASS | 22.900 | 1528384 | 40 |

### 对照：每核完整 batch（`bridge_oneshot` · stamp `p2a_oneshot_full_20261019T120655Z`）

语义不同：总 HashF = N×35（非共享 35）。corr 仅采 core0（假绿风险），ΣTD 仍反映并行。

| N | ΣTD (µs) | HashF/s = N×35/ΣTD |
|--:|---------:|-------------------:|
| 1 | 97.240 | 359934 |
| 7 | 99.940 | 2451471 |
| 40 | 114.780 | **12197247** |

原始：`/opt/cursor/artifacts/p2a_oneshot_shard_npu_ok/` · `/opt/cursor/artifacts/p2a_hin_full/`。

## 读数

- **真并行（共享 35）**：N=2…7 η≈1.8→4.5；N≈7–35 HashF/s 峰值区 ~1.6e6。  
- **短任务饱和**：再加核收益有限（调度开销）。  
- **满核独立作业**：oneshot N=40 ≈1.22e7 HashF/s（填片上界；≠ WOTS 同一步切分）。  
- P2a 命题（同一步切分）**成立**；P2b SoA 开闸。

## 工程产物

| 路径 | 说明 |
|------|------|
| `slh_bridge_multicore_layout.hpp` | 32B 槽布局 · `kMaxCores=40` |
| `WriteCorePassSlot32` in `slh_hash_batch_entry.cpp` | UB→GM DataCopy |
| `scripts/hidevlab/p2a_oneshot_shard_npu_lean.sh` | `NS_SHARD` 矩阵 |

## 下一刀

1. hi-N 复测（20/35/40）+ oneshot 每核完整 batch 对照（吞吐上界）。  
2. **P2b 开闸**：单核 L∈{2,4} Keccak-f SoA（决策文档条件已满足：P2a NPU 有读数）。  
3. 203/204 复用同一 HashF 填满手段（探针级，不进 stable）。

## 决策锚点

[`2026-10-19-吞吐向哈希下一步-决策.md`](2026-10-19-吞吐向哈希下一步-决策.md) · SIM [`2026-10-19-P2a-多AIV分片OneShot-SIM.md`](2026-10-19-P2a-多AIV分片OneShot-SIM.md)
