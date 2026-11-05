# STATUS — stable-fips205-slhdsa-sign-aiv-192f

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 `probe-f205-slhdsa-shake-device` 薄晋级 |
| 参数 | SLH-DSA-SHAKE-192f |
| 算子 | sign |
| Launch | AIV_ONLY · `blockDim=MULTI_INST` · 每核 `BATCH_INST=K` 份完整用例 |
| Golden | liboqs slh_*_internal（shake） |
| WOTS_PK | **NPU 默认 ON**（2026-10-20 `kN=24` + `XmssNode`←`WotsPkChainsFillBatch`；Sign −4.2%）；CPU/SIM 默认 OFF |
| BATCH 来源 | 2026-10-19 自 incubating `exp-fips205-slhdsa-sign-aiv-192f` 合入端到端 `BATCH_INST`（默认 K=1） |


## 2026-10-20 · WOTS_PK_BATCH

| WOTS_PK | ΣTD (µs) | vs OFF |
|--------:|---------:|-------:|
| 0 | 675571 | — |
| **1** | **647020** | **−4.2%** |

stamp `stable_sign_192f_wots_pk_batch_npu_20261020T093641Z` · qa：`…Sign-256f与stable192-WOTS_PK批.md`

## 端到端 Batch

| 环境变量 | 含义 |
|----------|------|
| `MULTI_INST=N` | 核数 / blockDim |
| `BATCH_INST=K` | 每核完整用例数（1..8）；总槽 `T=N·K` |

- SHAKE-128*（n=16）：K>1 走跨槽 Hash 批（FORS/WOTS/XMSS）。
- SHAKE-192/256 与 SHA2：阶段 0 核内串行槽。
- 验收口径同 incubating 全参数链（NPU 108/108 @ 2026-10-15）；stable 合入后以 CPU 冒烟 + 后续同机对照为准。
