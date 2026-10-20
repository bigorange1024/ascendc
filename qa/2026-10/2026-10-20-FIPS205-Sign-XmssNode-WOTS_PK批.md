# 2026-10-20 · FIPS205 Sign · XmssNode 接 WOTS_PK_BATCH · 整签优化效果

## 人话：有没有优化效果？

| 层级 | 有没有效果 | 说明 |
|------|------------|------|
| **整签 N1K1（本刀）** | **有，约 15%** | OFF 407218 → ON **346208** µs（Δ −61 ms） |
| **相对 auth 分片上界 ~60%** | 未吃满 | 本刀是**单 AIV ProcessInline**；多 AIV 叶分片仍是下一闸 |
| **正确性** | 绿 | CPU + NPU Sign σ=17088 PASS |
| **默认开关** | **NPU 默认 ON** | CPU/SIM 仍默认 OFF（SIM 历史偏慢）；NPU 默认已 corr 绿 |

## 命题

incubating shake-128f Sign：`XmssNode` auth 满链 WOTS 走 `WotsPkChainsFillBatch`（1×PRF + 15×F，batch=35，ProcessInline，禁 SyncAll）。  
对照标量 `WotsChain` OneShot；量整签 ΣTD vs 基线 407195 µs。

| 项 | 值 |
|----|-----|
| tip | `1f341372`（接线 `00ca943f`） |
| stamp | `sign_wots_pk_batch_sign_npu_20261020T071415Z` |
| Sign 基线 | 407195 µs |
| 口径 | ΣTD←msprof；%Sign=ΣTD/SIGN_BASE；禁 wall |

## NPU 结果（Sign · 2/2）

| WOTS_PK | corr | ΣTD (µs) | ops/s | %Sign | vs OFF |
|--------:|------|---------:|------:|------:|-------:|
| 0（标量） | PASS | **407218** | 2.456 | 100.01% | — |
| 1（批） | PASS | **346208** | 2.888 | 85.02% | **−61010 µs（−15.0%）** |

加速比 **407218 / 346208 ≈ 1.176×**。  
`aiv_time`：203610 → 173105 µs（同量级 −15%）。

### 旁证（误 lean 成 KeyGen · 勿当 Sign）

首轮 `gen_data` 未 export `SLH_MODE=sign` → 量到 KeyGen：OFF 17229 / ON 14013（约 −18.7%）。  
脚本已修；KeyGen 也受益于同一 `XmssNode` 批路径，但不替代整签读数。

## 与探针上界对照

| 路径 | 整签含义 |
|------|----------|
| 本刀 ProcessInline 单 AIV | **已接线**；整签约快 **15%** |
| 探针 `wots_xmss_auth_shard` N=35 | auth 大头 η≈19；若接到整签理论约快 **~60%** |
| 仅 WotsSign 分片 | 仅 ~9% Sign |

本刀吃掉「同核 35 链收批」；**跨核叶分片 + HashH 归约（Host/流同步）**仍未进 Sign。

## 复现

```bash
# CPU
cd examples/incubating/slh-dsa/shake/slh-dsa-shake-128f/aiv/exp-fips205-slhdsa-sign-aiv-128f
SLH_WOTS_PK_BATCH=1 bash run.sh -r cpu -v Ascend910B4

# NPU A/B lean（须 SLH_MODE=sign）
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 SIGN_BASE_US=407195 \
  bash scripts/hidevlab/sign_wots_pk_batch_npu_lean.sh
```

原始：`/opt/cursor/artifacts/sign_wots_pk_batch_sign_npu/` · 远端 `…/sign_wots_pk_batch_sign_npu_20261020T071415Z`

## 下一闸门

Sign 内 HT auth 叶 **多 AIV 分片**（探针已证 ~65% Sign / η≈19）；归约走 Host/两段 launch，**禁硬 SyncAll**。  
NPU `run.sh` 已默认 `SLH_WOTS_PK_BATCH=1`（CPU/SIM 仍 OFF）。  
多 AIV 垂直切片（同日 tip `5e244bf8`）：`SLH_WOTS_LEAF_SHARD` Wots leaf0 Host 两段 launch；chain 槽复用 gSig；CPU/NPU N=1/5/7 corr 绿。抬 HT auth / 整签仍待做。
