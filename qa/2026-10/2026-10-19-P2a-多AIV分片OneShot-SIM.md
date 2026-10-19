# 2026-10-19 · P2a 多 AIV 分片 OneShot · SIM 实验

## 命题

吞吐 KPI = 单核独立 HashF/s；填满先试 **多 AIV 分独立短 SHAKE**（WOTS 同一步模型：`batch=len` 路同形 F）。

探针：`ascendc-tests/probe-f205-slhdsa-shake-hash-batch`  
新增 `SLH_PROBE=bridge_oneshot_shard` + `MULTI_INST=N`（stride 分片，Host 汇总 `corePass[]`）。

## 结果摘要

| 环境 | 配置 | 结果 |
|------|------|------|
| **CPU** | shard `batch=35` · `MULTI_INST=5` | **PASS**（5/5 核对拍） |
| **SIM** | oneshot 单核 `batch∈{1,5,7,35}` | **PASS** · tick 见下表 |
| **SIM** | shard `MULTI_INST∈{2..5}` · 全核对拍 | **FAIL** · 稳定仅 **1/N** 核 `corePass=1` |

### 单核 SIM · tick ∝ L（`bridge_oneshot` · 128f · msg=64B→n=16）

| batch L | Total tick | tick/msg | 状态 |
|--------:|----------:|---------:|------|
| 1 | 2323 | 2323 | PASS |
| 5 | 33188 | 6638 | PASS |
| 7 | 44810 | 6401 | PASS |
| 35 | 206634 | 5904 | PASS |

读数：L≥5 时近似线性；L=1 固定开销占比高。原始：`/opt/cursor/artifacts/p2a_sim_oneshot_scale/`。

### SIM / NPU 多 AIV 正确性（已定位 · 2026-10-19 晚）

- 旧现象：`corePass` 仅 **1/N** 为 1（SIM `0 0 1 0 0`；NPU MI=5 `0 0 0 0 1`、MI=7 `0 0 1 0 0 0 0`）；CPU 全绿。  
- 即使每核跑**完整** batch（`SLH_SHARD_FULL`）仍仅 1/N → **非分片公式**。  
- 试过：去 `SyncAll`、Host 汇总、`GetSubBlockIdx()==0`、消息栈拷贝 — 未解，因未改 **落盘路径**。  
- **根因**：`corePass[bid] = localPass` 标量 `__gm__` 写；NPU/SIM DCache 不落 GM（同类：ML-DSA WriteOk / SLH WriteMetaSlot32）。其余槽保持 Host 初值 0，故「随机」仅 1 槽可见。  
- **修复**：`WriteCorePassSlot32`（UB→GM DataCopy，每核 32B 槽；tiling 头 pad→32 对齐）+ Host 读槽 word0。  
- Cloud CPU 复验：MI=1/5/7 · `corePass` 全 1 · PASS。  
- **待 cannlab NPU**：`MULTI_INST∈{1,5,7}` 复测（`ASCENDC_CASE_SUPPORTS_NPU=1`）。

## 工程产物

| 路径 | 说明 |
|------|------|
| `slh_bridge_oneshot_shard_ub.hpp` | stride 分片 OneShot |
| `scripts/run_p2a_sim_oneshot_scale.sh` | 单核 batch 扫线 |
| `scripts/run_p2a_oneshot_shard_sim.sh` | 多 AIV 矩阵（SIM 全核对拍会红） |

## 下一刀

1. **NPU**：同探针 `bridge_oneshot_shard` · `batch=35` · `MULTI_INST∈{1,5,7}` · lean ΣTD（机时「要用」）。  
2. 修 SIM 多 AIV OneShot 根因（可选，不挡 NPU）。  
3. 过 NPU 再开 P2b（单核 L 路置换砖块）。

## 决策锚点

[`2026-10-19-吞吐向哈希下一步-决策.md`](2026-10-19-吞吐向哈希下一步-决策.md)
