# 2026-10-20 · WOTS leaf0 shard_pk · 两段 Host launch · NPU

## 命题

签内最小归约切面：chain 分片写 GM → **归约** → core0 ShakeT 对拍 `kGoldenPk`。  
要回答：**有没有优化效果**（相对仅 chain 对拍的 `wots_leaf0_shard`）。

| 项 | 值 |
|----|-----|
| 探针 | `wots_leaf0_shard_pk` |
| 机 | CANNLab Ascend910B3 · tip `93b6f676` |
| stamp | `wots_leaf0_shard_pk_npu_20261020T062308Z` |
| 口径 | ΣTD ← msprof（**两段 kernel 合计**）；leaf0/s=1e6/ΣTD；η=ΣTD(pk_N1)/ΣTD(N)；禁 wall |

## 工程结论（SyncAll）

| 路径 | NPU 结果 |
|------|----------|
| 硬 `SyncAll()` + `AIV_ONLY` | **507015**（核异常，corePass 全 0） |
| 硬 `SyncAll()` + `MIX_AIV_1_0` + `SetSysWorkspaceForce` 16MiB | 仍 **507015** |
| 软 SyncAll（GM 忙等）+ `AIV_ONLY` | MI=1 PASS；**MI=5 挂死**（exit 124） |
| 算链+写槽、无同步 | PASS（同 `wots_leaf0_shard`） |

**修复**：禁设备 SyncAll。Host **两段 launch**：① `MULTI_INST=N` 写 chain 槽；② `blockDim=1` ShakeT。段间 `aclrtSynchronizeStream`。

## 结果（8/8）

| tag | N | corr | ΣTD (µs) | η | leaf0/s |
|-----|--:|------|---------:|--:|--------:|
| chain_n1 | 1 | PASS | 1756.6 | — | 569 |
| chain_n5 | 5 | PASS | 363.6 | — | 2751 |
| chain_n7 | 7 | PASS | 266.3 | — | 3755 |
| chain_n35 | 35 | PASS | 111.6 | — | 8959 |
| **pk_n1** | 1 | PASS | **1828.3** | 1.00 | 547 |
| **pk_n5** | 5 | PASS | **406.9** | **4.49** | 2458 |
| **pk_n7** | 7 | PASS | **308.1** | **5.93** | 3246 |
| **pk_n35** | 35 | PASS | **133.8** | **13.67** | **7476** |

corePass：全 1。

### 有没有优化效果（对用户）

| 对照 | 读数 |
|------|------|
| pk vs chain 同 N | ΔΣTD ≈ **+22…+72 µs**（Host 同步 + 第二段 ShakeT） |
| pk η @N=35 | **13.7×**（chain 同机 ≈15.7×）——归约**略稀释**但仍是真加速 |
| 相对串行 pk_N1 | N=35 仍从 1828 µs → 134 µs |

**一句话**：分片加速在带 PK 归约后**仍然成立**；代价是固定量级的第二段 + Host 同步，不是 SyncAll 墙。

## 对 Sign 的含义

- 设备侧 `SyncAll` **不能**当签内多 AIV 汇聚原语（本栈 AIV_ONLY 路径）。  
- 可用模式：**分片算 → GM → Host/流同步 → 单核归约**（或未来可证的其它跨核原语）。  
- 切面开销相对 WOTS leaf0 工作量很小（N=35 时 ~20 µs 级），**不否定** HT/WOTS 稀释上界叙事；签内接线要按两段/流同步改，不能照搬硬 SyncAll。

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 ASCENDC_CASE_SUPPORTS_NPU=1 \
  NS_SHARD="1 5 7 35" RUN_CHAIN_BASELINE=1 \
  bash scripts/hidevlab/wots_leaf0_shard_pk_npu_lean.sh
```

原始：`/opt/cursor/artifacts/wots_leaf0_shard_pk_npu/` · 远端 `…T062308Z`

## 开销续测（同日）

隔离读数见 [`2026-10-20-WOTS-SyncAll相对Host两段-开销隔离-NPU.md`](2026-10-20-WOTS-SyncAll相对Host两段-开销隔离-NPU.md)：软 SyncAll **+102 µs** vs Host 两段 **+34 µs** → **不用 SyncAll**。

## 下一刀

- 把「两段 Host / 流同步归约」接到 incubating Sign 的 WotsSign/Xmss 叶（冷路径）  
- 或继续吃满核吞吐（`MULTI_INST×BATCH_INST`）——与延迟稀释正交
