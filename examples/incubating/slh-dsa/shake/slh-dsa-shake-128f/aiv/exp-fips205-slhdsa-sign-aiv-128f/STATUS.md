# STATUS — exp-fips205-slhdsa-sign-aiv-128f

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 `probe-f205-slhdsa-shake-device` 薄晋级 |
| 参数 | SLH-DSA-SHAKE-128f |
| 算子 | sign |
| Launch | AIV_ONLY · `blockDim=MULTI_INST` · 每核 `BATCH_INST=K` 份完整用例 |
| Golden | liboqs slh_*_internal（shake） |

## 端到端 Batch（2026-10-13）

| 环境变量 | 含义 |
|----------|------|
| `MULTI_INST=N` | 核数 / blockDim |
| `BATCH_INST=K` | 每核完整签名数（1..8）；总槽 `T=N·K` |

**Sign 且 K>1（B3 + tile=4）**：跨签名批 `FORS_PRF` + FORS auth + HT/`XmssNode` + **`WotsSign` + `XmssPkFromSig`**；`kHtCrossTile=kBatchTile=4`；产出 K 份完整 σ。

### CPU 对拍（liboqs）

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS |
| 1 | 2 | 2 | PASS（B3） |
| 1 | 4 | 4 | PASS（tile=4 单轮） |
| 1 | 8 | 8 | PASS |
| 2 | 2 | 4 | PASS |

### NPU 对拍（HiDevLab Ascend910B3）

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS（B2 机时） |
| 1 | 8 | 8 | PASS（B2 机时） |
| 2 | 2 | 4 | PASS（B2 机时） |
| B3/tile4 / 满核 | — | — | **待机时**：`slhdsa_batch_e2e_npu_chain.sh` |

### NPU lean Σ Task Duration（禁 host wall）

#### B0（仅跨批 FORS_PRF）· stamp `…T041009Z`

| N | K | slots | ΣTD (µs) | sig/s |
|---|---|------:|---------:|------:|
| 1 | 1 | 1 | 394871.410 | 2.532 |
| 1 | 8 | 8 | 3134651.390 | 2.552 |
| 2 | 2 | 4 | 783762.599 | 5.104 |

#### B1（PRF + ForsNode auth）· stamp `…T042736Z`

| N | K | slots | ΣTD (µs) | sig/s |
|---|---|------:|---------:|------:|
| 1 | 1 | 1 | 394325.519 | 2.536 |
| 1 | 8 | 8 | 3342054.754 | 2.394 |
| 2 | 2 | 4 | 836155.087 | 4.784 |

#### B2（+ HT/XmssNode 跨批）· stamp `…T060059Z` + K8 retry `…T060906Z`

| N | K | slots | status | ΣTD (µs) | sig/s | 均摊 ΣTD |
|---|---|------:|--------|---------:|------:|---------:|
| 1 | 1 | 1 | PASS | 394289.638 | 2.536 | 394290 |
| 1 | 8 | 8 | PASS | **2741050.326** | **2.919** | **342631** |
| 2 | 2 | 4 | PASS | **685784.582** | **5.833** | 171446 |

读数：K=8 均摊较 K=1 **约 −13%**；相对 B0 K=8 ΣTD **约 −12.6%**；N2K2 相对 B0 **约 −12.5%**。  
产物：`/opt/cursor/artifacts/slhdsa_batch_inst_lean_b2/`

### SIM（camodel Ascend910B4）— **已停**

| N | K | 预算 | 结果 | 备注 |
|---|---|------|------|------|
| 1 | 1 | 28800s | **TIMEOUT rc=124** | wall≈36006s；无 `Total tick` / 无对拍。`batch_k1_sim_timeout8h.log` |
| 1 | 1 | 86400s | **USER HALT** | ~21min 后按「8h 跑不完=有问题」停掉全链 |

工程修复（SIM 可编过）：AICore 栈 ≤32KB（`noinline` + tile=2 + forsBuf×kN）；`run.sh` `cd` 用例目录。

**有界排查结论（已停，不再开长 SIM）**：见 `/opt/cursor/artifacts/batch_sim_diag_summary.log`。

| 检查 | 结果 |
|------|------|
| K=1 代码路径 | `RunSignSlotSerial`；无死循环嫌疑 |
| 工作量模型 | Sign/Verify oneshot ≈**16×**（`XmssNode` 为认证路径重建整棵 WOTS 子树 × d=22）→ 按 Verify≈2.1h 外推 Sign SIM ≈**~35h** |
| ≤10min 烟测 | 硬杀 600s；dump 持续增长 → **在算，不是僵死** |

因此：8–10h 无 `Total tick` **更像算力/仿真过重 + dump I/O**，不是 Batch 改坏挂死。

### 门禁（2026-10-13 用户钉死）

| 环境 | BATCH 端到端 Sign |
|------|-------------------|
| CPU | 要（已绿：N×K = 1×1 / 1×2 / 1×8 / 2×2） |
| **SIM** | **排除** — 不再作为门禁，不重开全量 Sign SIM |
| **NPU** | **直接上机** — 机时到了再跑正确性 + lean ΣTD（含 `BATCH_INST`） |
