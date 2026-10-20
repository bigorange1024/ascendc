# 2026-10-20 · FIPS205 XMSS auth × WOTS 分片 · 稀释上界

## 人话：有没有优化效果？

| 层级 | 有没有效果 | 说明 |
|------|------------|------|
| **XMSS auth 满链 WOTS 这块活** | **有，极大** | 单核 → 35 核约 **19×**；占整签 **~65%** |
| **若接到整签（尚未接线）** | **理论上可快约 60%** | 407 − 263 + 14 ≈ **158 ms** |
| **对比上一刀「22×WotsSign 上界」** | 那刀只摸到边 | 仅 ~9% Sign；**auth 才是 HT 大头** |
| **当前 Sign 二进制** | **还没有** | 探针；层内叶可分片，树 HashH 归约另接（禁硬 SyncAll） |

## 命题

128f：`hp=3` → 每层 XMSS auth 旁路 = \(2^0+2^1+2^2=7\) 颗**满长** WOTS leaf（`XmssNode`）。  
× `d=22` → **154** × leaf0。探针 `wots_xmss_auth_shard`：同 launch 内顺序跑 154 次 chain 分片。

| 项 | 值 |
|----|-----|
| tip | `d835cc30` |
| stamp | `wots_xmss_auth_shard_npu_20261020T065407Z` |
| Sign 基线 | 407195 µs |
| 口径 | ΣTD←msprof；%Sign=ΣTD/Sign；η=ΣTD(N1)/ΣTD(N)；禁 wall |

## NPU 结果（4/4）

| N | corr | ΣTD (µs) | η | %Sign |
|--:|------|---------:|--:|------:|
| 1 | PASS | **263232** | 1.00 | **64.65%** |
| 5 | PASS | 53691 | **4.90** | 13.19% |
| 7 | PASS | 38836 | **6.78** | 9.54% |
| 35 | PASS | **13925** | **18.90** | **3.42%** |

### 对照：仅 WotsSign 上界 `wots_ht_d_shard`（22×leaf0）

| | auth 154× | WotsSign 22× |
|--|----------:|-------------:|
| N=1 %Sign | **64.6%** | 9.2% |
| N=35 ΣTD | 13.9 ms | 1.9 ms |
| 整签上界加速 | **~60%** | ~9% |

比值 ≈7×，与每层 auth 叶数 7 一致。

## 整签含义（算术）

- 单核 auth 大头：263 / 407 ≈ **65%** Sign  
- 35 核切后：13.9 ms  
- 若 Sign 内各层 auth 满链均可同等分片：整签约 **407 − 263 + 14 ≈ 158 ms** → **约快 61%**  
- **前提**：层内叶 WOTS 分片 + 树 HashH 归约用流同步/两段 launch（设备 SyncAll 不可用）；真树依赖会略损 η

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 ASCENDC_CASE_SUPPORTS_NPU=1 \
  NS_SHARD="1 5 7 35" SIGN_BASE_US=407195 \
  bash scripts/hidevlab/wots_xmss_auth_shard_npu_lean.sh
```

原始：`/opt/cursor/artifacts/wots_xmss_auth_shard_npu/`

## 下一闸门

incubating Sign：优先接 **XmssNode / auth 叶** 的 chain 分片（收益远大于只切 WotsSign）；归约走 Host/流同步，禁硬 SyncAll。  
**进度（同日）**：单 AIV `SLH_WOTS_PK_BATCH` 已接线，整签 **−15%**（见 `2026-10-20-FIPS205-Sign-XmssNode-WOTS_PK批.md`）；多 AIV 叶分片仍待进真签。
