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

**Sign 且 K>1**：跨签名批 `FORS_PRF`（`ProcessInline` batch=K，按树索引横切），再逐份拼 auth path + HT；产出 K 份完整 σ。

### CPU 对拍（liboqs）

| N | K | slots | 结果 |
|---|---|-------|------|
| 1 | 1 | 1 | PASS（串行基线） |
| 1 | 2 | 2 | PASS（跨签名批 FORS_PRF） |
| 1 | 8 | 8 | PASS |
| 2 | 2 | 4 | PASS |

日志：`/opt/cursor/artifacts/batch_k{1,2,8}_cpu.log` · `batch_n2_k2_cpu.log`
