# 2026-10-20 · WOTS SyncAll vs Host 两段 launch · 开销隔离 · NPU

## 命题

cannbot 称软 SyncAll（「轻量」多核同步）也有开销——**到底多大**？能否用单 launch + SyncAll 代替 Host 两段 launch？

| 项 | 值 |
|----|-----|
| 探针 | `wots_leaf0_shard_pk` + `SLH_WOTS_PK_BARRIER={none,soft,hard,host}` |
| 机 | CANNLab Ascend910B3 · tip `f181da3d`（ccec `-D` 修复后） |
| stamp | `wots_pk_barrier_overhead_npu_20261020T101346Z` |
| 口径 | ΣTD ← msprof；Δ = ΣTD − ΣTD(none@同 N)；禁 wall |

## 工程结论（先看）

| 路径 | NPU |
|------|-----|
| **软 SyncAll** @MI=1 | PASS；相对 fused-none **+102 µs** |
| 软 SyncAll @MI=5 | **挂死**（exit 124） |
| 硬 SyncAll @MI=1/5 | **507015** |
| Host 两段 @MI=1 | PASS；相对 fused-none **+34 µs**（2×launch：1709+36 µs） |
| Host 两段 @MI=5 | PASS（ΣTD 390 µs） |

**一句话**：软 SyncAll 开销 ≈ **102 µs**，比 Host 两段税（≈**34 µs**）还贵约 **3×**；且多核不可用。签内归约 **继续 Host 两段，禁设备 SyncAll**。

## 结果表

| tag | barrier | N | corr | ΣTD (µs) | Δ vs none | note |
|-----|---------|--:|------|---------:|----------:|------|
| mi1_none | none | 1 | PASS | **1711.8** | 0 | 融合基线（无屏障） |
| mi1_soft | soft | 1 | PASS | **1813.8** | **+102.0** | 软 SyncAll 开销 |
| mi1_hard | hard | 1 | FAIL | — | — | 507015 |
| mi1_host | host | 1 | PASS | **1745.4** | **+33.6** | 两段：1709.2 + 36.2 |
| mi5_host | host | 5 | PASS | 389.6 | — | 多核 OK |
| mi5_soft | soft | 5 | FAIL | — | — | timeout 124 |
| mi5_hard | hard | 5 | FAIL | — | — | 507015 |

## 对 cannbot「轻量 SyncAll 也有开销」的量化

- 软 SyncAll = GM 旗轮询；即便 **usedCores=1** 仍量到 **~100 µs** 级（本叶约 6%）。  
- Host 第二段 ShakeT 本身 ~36 µs；整段相对融合仅 **+34 µs**（launch/同步税被 ΣTD 口径吃掉大部分）。  
- 多核场景设备 SyncAll **不可用** → 开销争论无意义；工程路径已是 Host。

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 ASCENDC_CASE_SUPPORTS_NPU=1 \
  bash scripts/hidevlab/wots_shard_pk_barrier_overhead_npu_lean.sh
```

原始：`/opt/cursor/artifacts/barrier_overhead_npu/` · 远端 `…T101346Z`

## 决策

**不用了**（设备 SyncAll）。默认 `SLH_WOTS_PK_BARRIER=host`。
