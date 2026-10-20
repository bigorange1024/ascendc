# 2026-10-20 · FIPS205 HT × shard_pk（含归约）稀释上界

## 人话：有没有优化效果？

| 层级 | 有没有效果 | 说明 |
|------|------------|------|
| **d=22 层 ×（分片+Host 同步+ShakeT）** | **有，很大** | 单核 → 35 核约 **15.4×** |
| **相对仅 chain 的 HT 探针** | 归约有代价、不改结论 | N=35：1895→2607 µs（+0.7 ms）；%Sign 0.47→**0.64** |
| **若接到整签（尚未接线）** | **仍约 ~9% 整签加速上界** | 407 − 40.1 + 2.6 ≈ **370 ms** |
| **当前 Sign 二进制** | **还没有** | 探针；设备 SyncAll 不可用，须两段 Host / 流同步 |

## 命题

在已证「设备 SyncAll=507015」之后，用 **`SLH_HT_D=22` × `wots_leaf0_shard_pk`**（每层：写链→同步→ShakeT）估 **含归约** 的 HT-WOTS 稀释。

| 项 | 值 |
|----|-----|
| tip | `d330efe1` |
| stamp | `wots_ht_d_shard_pk_npu_20261020T064352Z` |
| Sign 基线 | 407195 µs |
| 口径 | ΣTD←msprof（22×两段=44 kernel 合计）；禁 wall |

## NPU 结果（4/4）

| N | corr | ΣTD (µs) | η | %Sign |
|--:|------|---------:|--:|------:|
| 1 | PASS | **40079** | 1.00 | **9.84%** |
| 5 | PASS | 8810 | **4.55** | 2.16% |
| 7 | PASS | 6571 | **6.10** | 1.61% |
| 35 | PASS | **2607** | **15.37** | **0.64%** |

### 对照：仅 chain 的 `wots_ht_d_shard`（同日）

| N | chain ΣTD | +pk ΣTD | Δ |
|--:|----------:|--------:|--:|
| 1 | 37624 | 40079 | +2455 |
| 5 | 7685 | 8810 | +1125 |
| 7 | 5542 | 6571 | +1029 |
| 35 | 1895 | 2607 | **+712** |

N=35 时每层归约摊销 ≈ **32 µs**（与单层 shard_pk vs chain 的 +22 µs 同量级 + 多层 Host 同步）。

## 整签含义

- 含归约单核大头：40.1 / 407 ≈ **9.8%** Sign  
- 35 核切后：2.6 ms  
- 整签算术上界：约 **快 9%**（真 WotsSign 更短 → 实际略小）  
- **接线约束**：禁设备 SyncAll；层内用「分片→流同步→单核归约」

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 ASCENDC_CASE_SUPPORTS_NPU=1 \
  NS_SHARD="1 5 7 35" HT_D=22 SIGN_BASE_US=407195 \
  bash scripts/hidevlab/wots_ht_d_shard_pk_npu_lean.sh
```

原始：`/opt/cursor/artifacts/wots_ht_d_shard_pk_npu/`

## 下一闸门

incubating Sign：按两段/流同步把 WotsSign 层内分片接进去，再测整签 ΣTD（勿硬 SyncAll）。
