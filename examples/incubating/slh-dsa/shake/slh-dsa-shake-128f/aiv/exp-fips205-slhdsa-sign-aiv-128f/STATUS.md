# STATUS — exp-fips205-slhdsa-sign-aiv-128f

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 `probe-f205-slhdsa-shake-device` 薄晋级 |
| 参数 | SLH-DSA-SHAKE-128f |
| 算子 | sign |
| Launch | AIV_ONLY · `blockDim=MULTI_INST` · 每核 `BATCH_INST=K` 份完整用例 |
| Golden | liboqs slh_*_internal（shake） |

## 2026-10-20 · XmssNode WOTS_PK_BATCH（单 AIV）

| 项 | 值 |
|----|-----|
| 开关 | `SLH_WOTS_PK_BATCH`；**NPU 默认 ON**，CPU/SIM 默认 OFF |
| NPU N1K1 | OFF **407218** → ON **346208** µs（**−15.0%** / 1.176×） |
| stamp | `sign_wots_pk_batch_sign_npu_20261020T071415Z` |
| qa | `qa/2026-10/2026-10-20-FIPS205-Sign-XmssNode-WOTS_PK批.md` |

## HT auth 多 AIV / Sign Host

契约：`include/slh_sign_auth_shard_design.hpp` · 实现：`slh_sign_auth_shard.hpp`。

| 切片 | 状态 |
|------|------|
| `SLH_WOTS_LEAF_SHARD` leaf0 | CPU/NPU N=1/5/7 corr 绿 |
| `SLH_XMSS_AUTH_SHARD` 7 叶 | lean η@35≈**22.6**（N1=14985→N35=664 µs）；stamp `…T075227Z` |
| **`SLH_SIGN_AUTH_SHARD` ×22 层** | **整签 N35 ΣTD=84407 µs（vs 实测 ON 351929：−76%）**；stamp `…T081648Z` |

禁设备 SyncAll；垂直切片 lean 须 `SLH_XMSS_AUTH_SELFCHECK=0`。

### 2026-10-20 · Sign Host 22 层（整签）

| N | mode | ΣTD (µs) | vs ON |
|--:|------|---------:|------:|
| 1 | baseline | 351929 | — |
| 1 | shard | 393604 | +11.8% |
| 5 | shard | 138818 | −60.6% |
| 7 | shard | 120583 | −65.7% |
| **35** | **shard** | **84407** | **−76.0%** |

qa：`qa/2026-10/2026-10-20-FIPS205-Sign-Host-auth-22层分片.md`

## 端到端 Batch（B3 + tile=4）

| 环境变量 | 含义 |
|----------|------|
| `MULTI_INST=N` | 核数 / blockDim |
| `BATCH_INST=K` | 每核完整签名数（1..8）；总槽 `T=N·K` |

**Sign 且 K>1**：跨签名批 `FORS_PRF` + FORS auth/`ForsNode` + HT/`XmssNode` + `WotsSign` + `XmssPkFromSig`；`kHtCrossTile=kBatchTile=4`；产出 K 份完整 σ。  
**同树 KeyGen/Verify 且 K>1**：亦走跨槽批（详见 keygen/verify 专用树 STATUS；KV e2e：`slhdsa_batch_kv_e2e_20261014T081406Z`）。

### CPU 对拍（liboqs）

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS |
| 1 | 2 | 2 | PASS |
| 1 | 4 | 4 | PASS（tile=4） |
| 1 | 8 | 8 | PASS |
| 2 | 2 | 4 | PASS |

### NPU 对拍（HiDevLab Ascend910B3 · 2026-10-14 B3）

stamp 链：`slhdsa_batch_e2e_chain_20261014T074734Z`

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS |
| 1 | 4 | 4 | PASS |
| 1 | 8 | 8 | PASS |
| 2 | 2 | 4 | PASS |

### NPU lean Σ Task Duration（禁 host wall）· B3

口径：ΣTD µs；**sig/s = (N×K)/(ΣTD×1e-6)**

| N | K | slots | status | ΣTD (µs) | sig/s | 均摊 ΣTD |
|---|---|------:|--------|---------:|------:|---------:|
| 1 | 1 | 1 | PASS | 394670.960 | 2.534 | 394671 |
| 1 | 4 | 4 | PASS | 1330446.140 | 3.007 | 332612 |
| 1 | 8 | 8 | PASS | 2663789.540 | 3.003 | 332974 |
| 2 | 2 | 4 | PASS | 675358.300 | 5.923 | 168840 |
| **40** | **1** | 40 | PASS | 394752.740 | **101.329** | — |
| **40** | **8** | 320 | PASS | 2669344.280 | **119.880** | — |

相对 B2（K8 ΣTD≈2741050 / sig/s≈2.919）：B3 K8 ΣTD≈**2663789**（sig/s≈**3.003**，约再 −2.8%）。  
K=8 均摊 vs K=1：约 **−15.6%**。满核 `40×8` 相对 `40×1` 吞吐约 **+18.3%**。

产物：`/opt/cursor/artifacts/slhdsa_batch_e2e_chain_20261014T074734Z/`  
脚本：`scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`

### 历史 lean（对照）

见 git 历史 / 此前 B0–B2 段落；以本表 B3 为当前口径。

### SIM（camodel）— **已停**

全量 Sign SIM 排除门禁（工作量过大，非 Batch 挂死）。

## 2026-10-14 BATCH all-params NPU

- 全参数 36 算子 e2e：`slhdsa_batch_allparams_20261014T090125Z` → **108/108 PASS**（CPU 72/72）
- 详见 `AGENT_HANDOFF.md` / `/opt/cursor/artifacts/slhdsa_batch_allparams_npu_COVERAGE.md`

### 2026-10-15 加固复测

- `slhdsa_batch_allparams_retest_20261015T005622Z` → **108/108 PASS · 0 FAIL**（36/36）
