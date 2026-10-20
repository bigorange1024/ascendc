# 2026-10-20 · FIPS205 Sign 树 · XMSS auth 7 叶分片

## 人话：有没有优化效果？

| 层级 | 有没有效果 | 说明 |
|------|------------|------|
| **单层 XMSS auth（7 满链叶）** | **有，极大** | N=1→35：ΣTD **14985→664** µs，**η≈22.6** |
| **相对整签（WOTS_PK_BATCH=ON 基线 346208）** | 单层仅 ~4.3%→0.19% | ×22 层才是 HT auth 大头 |
| **若 22 层同等分片接到整签** | **理论上可再吃掉 auth 大头** | 22×15≈330 ms（N1）→22×0.66≈**15 ms**（N35） |
| **当前整签二进制** | **尚未** | 垂直切片；Host 每层两段 launch 待串进 Sign |

## 命题

抬 `SLH_WOTS_LEAF_SHARD` → `SLH_XMSS_AUTH_SHARD`：一层 XMSS auth（hp=3 → 1+2+4=7 叶）真 ADRS + HashH；Host SHARD→sync→REDUCE；禁 SyncAll。  
设备自检（vs 标量 `XmssNode`）仅 corr；**lean 关自检**（否则 η 被标量淹没 ≈1.9）。

| 项 | 值 |
|----|-----|
| tip | `7cfab87d` |
| stamp | `xmss_auth_shard_sign_npu_20261020T075227Z` |
| Sign ON 基线 | 346208 µs |
| 口径 | ΣTD←msprof（两段 launch 累加）；η=N1/N；禁 wall |

## NPU 结果（lean · 自检 OFF · 4/4）

| N | corr* | ΣTD (µs) | η | %SignON |
|--:|-------|---------:|--:|--------:|
| 1 | PASS | **14985** | 1.00 | 4.33% |
| 5 | PASS | 3189 | **4.70** | 0.92% |
| 7 | PASS | 2345 | **6.39** | 0.68% |
| 35 | PASS | **664** | **22.57** | **0.19%** |

\*corr：N=1 自检 ON 绿；lean 二进制自检 OFF。

### 对照：首轮误含自检（作废读数）

N1=30098 / N35=15905 / η≈1.89 — REDUCE 内标量 `XmssNode`×3 主导。已闸门 `SLH_XMSS_AUTH_SELFCHECK`。

### 对照：探针 154×leaf0（无 HashH）

| | 本刀 7 叶 | 探针 154 叶 |
|--|----------:|------------:|
| N1 ΣTD | 15.0 ms | 263 ms |
| N35 η | **22.6** | 18.9 |
| 比值 N1 | — | ≈17.5×（≈154/7） |

## 整签算术（上界）

- 单层 N1≈15 ms → **22 层串行 Host** ≈ **330 ms** auth（略高于探针 263 ms：含 HashH + 每层双 launch 税）  
- N35 ≈ **15 ms** auth  
- 叠在 Sign ON 346 ms：若 auth 仍约占大头，整签可逼近 **346 − auth_N1 + 15**；精确值待 Host 环接入后实测  

## 复现

```bash
# CPU corr
SLH_MODE=wots SLH_XMSS_AUTH_SHARD=1 MULTI_INST=5 SLH_WOTS_PK_BATCH=0 \
  bash run.sh -r cpu -v Ascend910B4

# NPU lean
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 SIGN_BASE_US=346208 \
  bash scripts/hidevlab/xmss_auth_shard_sign_npu_lean.sh
```

## 下一闸门

Sign Host：FORS → **for layer in 0..d-1: auth 7 叶两段 launch → WotsSign → PkFromSig**；测整签 ΣTD vs 346208 / 407218。
