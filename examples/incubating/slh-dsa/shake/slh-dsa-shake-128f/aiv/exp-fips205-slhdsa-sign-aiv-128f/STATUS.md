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

### SIM（camodel Ascend910B4）— **已停**

| N | K | 预算 | 结果 | 备注 |
|---|---|------|------|------|
| 1 | 1 | 28800s | **TIMEOUT rc=124** | wall≈36006s；无 `Total tick` / 无对拍。`batch_k1_sim_timeout8h.log` |
| 1 | 1 | 86400s | **USER HALT** | ~21min 后按「8h 跑不完=有问题」停掉全链 |

工程修复（SIM 可编过）：AICore 栈 ≤32KB（`noinline` + tile=2 + forsBuf×kN）；`run.sh` `cd` 用例目录。

**结论（待查）**：Verify-128f SIM ≈7685s / tick≈35M 曾绿；本轮 Sign K=1 串行路径 10h 仍无收尾，**不按「正常偏慢」继续空转**。优先查：是否挂死/路径回归，而非加预算硬扛。
