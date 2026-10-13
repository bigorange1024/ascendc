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

### SIM（camodel Ascend910B4）

| N | K | 预算 | 结果 | 备注 |
|---|---|------|------|------|
| 1 | 1 | 28800s | **TIMEOUT rc=124** | wall≈36006s；未出 σ / 未对拍。日志 `batch_k1_sim_timeout8h.log` |
| 1 | 1 | **86400s** | **RUNNING** | 2026-10-13T14:27Z 重开；链式脚本将续跑 K=2、K=8 |

工程修复（SIM 可链）：AICore 栈 ≤32KB（`noinline` + tile=2 + forsBuf×kN）；`run.sh` `cd` 用例目录。

历史对照：Verify-128f SIM ≈7685s；Sign 全量 ≫ Verify（本轮 10h 仍未完成）。
