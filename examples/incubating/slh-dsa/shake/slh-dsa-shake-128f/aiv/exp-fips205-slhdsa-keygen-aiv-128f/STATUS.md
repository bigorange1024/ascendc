# STATUS — exp-fips205-slhdsa-keygen-aiv-128f

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 `probe-f205-slhdsa-shake-device` 薄晋级 |
| 参数 | SLH-DSA-SHAKE-128f |
| 算子 | keygen |
| Launch | AIV_ONLY · `blockDim=MULTI_INST` · 每核 `BATCH_INST=K` 份完整用例 |
| Golden | liboqs slh_*_internal（shake） |

## 端到端 Batch（跨槽 `XmssNodeCrossBatchK` · tile=4）

| 环境变量 | 含义 |
|----------|------|
| `MULTI_INST=N` | 核数 / blockDim |
| `BATCH_INST=K` | 每核完整 KeyGen 数（1..8）；总槽 `T=N·K` |

**KeyGen 且 K>1**：跨槽批顶层 XMSS `XmssNode`（`kHtCrossTile=4`）；产出 K 份完整 pk/sk。

### CPU 对拍（liboqs）

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS |
| 1 | 2 | 2 | PASS |
| 1 | 4 | 4 | PASS |
| 1 | 8 | 8 | PASS |
| 2 | 2 | 4 | PASS |

### NPU 对拍（HiDevLab Ascend910B3 · 2026-10-14）

stamp 链：`slhdsa_batch_kv_e2e_20261014T081406Z`

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS |
| 1 | 4 | 4 | PASS |
| 1 | 8 | 8 | PASS |
| 2 | 2 | 4 | PASS |

### NPU lean Σ Task Duration（禁 host wall）

口径：ΣTD µs；**ops/s = (N×K)/(ΣTD×1e-6)**

| N | K | slots | status | ΣTD (µs) | ops/s |
|---|---|------:|--------|---------:|------:|
| 1 | 1 | 1 | PASS | 17262.020 | 57.931 |
| 1 | 4 | 4 | PASS | 55792.660 | 71.694 |
| 1 | 8 | 8 | PASS | 111573.280 | 71.702 |
| 2 | 2 | 4 | PASS | 27934.040 | 143.194 |
| **40** | **1** | 40 | PASS | 17269.800 | **2316.182** |
| **40** | **8** | 320 | PASS | 111585.540 | **2867.755** |

K=8 均摊 vs K=1：约 **−23.8%** ΣTD/op。满核 `40×8` 相对 `40×1` 吞吐约 **+23.8%**。

产物：`/opt/cursor/artifacts/slhdsa_batch_kv_e2e_20261014T081406Z/`  
脚本：`scripts/hidevlab/slhdsa_batch_kv_e2e_npu_chain.sh`

### SIM

KeyGen 批路径以 **CPU+NPU** 为准；全量 SIM 非本波门禁。

## 2026-10-14 BATCH all-params NPU

- 全参数 36 算子 e2e：`slhdsa_batch_allparams_20261014T090125Z` → **108/108 PASS**（CPU 72/72）
- 详见 `AGENT_HANDOFF.md` / `/opt/cursor/artifacts/slhdsa_batch_allparams_npu_COVERAGE.md`

### 2026-10-15 加固复测

- `slhdsa_batch_allparams_retest_20261015T005622Z` → **108/108 PASS · 0 FAIL**（36/36）
