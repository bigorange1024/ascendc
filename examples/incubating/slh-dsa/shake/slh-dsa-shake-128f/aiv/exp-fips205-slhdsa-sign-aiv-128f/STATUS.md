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

**Sign 且 K>1**：跨签名批 `FORS_PRF`（`ProcessInline` batch=tile≤2，按树索引横切），再逐份拼 auth path + HT；产出 K 份完整 σ。

### CPU 对拍（liboqs）

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS |
| 1 | 2 | 2 | PASS（跨签名批 FORS_PRF） |
| 1 | 8 | 8 | PASS |
| 2 | 2 | 4 | PASS |

### NPU 对拍（HiDevLab Ascend910B3 · 2026-10-14）

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS |
| 1 | 8 | 8 | PASS（跨签名批 FORS_PRF） |
| 2 | 2 | 4 | PASS |

### NPU lean Σ Task Duration（禁 host wall）

stamp：`slhdsa_batch_inst_lean_20261014T041009Z`  
口径：ΣTD µs ← msprof `op_summary*.csv`；**sig/s = (N×K)/(ΣTD×1e-6)**

| N | K | slots | status | ΣTD (µs) | sig/s |
|---|---|------:|--------|---------:|------:|
| 1 | 1 | 1 | PASS | 394871.410 | 2.532 |
| 1 | 8 | 8 | PASS | 3134651.390 | 2.552 |
| 2 | 2 | 4 | PASS | 783762.599 | 5.104 |

产物：`/opt/cursor/artifacts/slhdsa_batch_inst_lean_20261014T041009Z/` · 脚本 `scripts/hidevlab/slhdsa_batch_inst_lean_taskdur.sh`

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
