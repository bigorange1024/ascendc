# probe-f205-slhdsa-sha2-hash-batch

FIPS 205 **SLH-DSA-SHA2** 哈希砖块：单用例 / Batch（对齐 SHAKE `shake-hash-batch` 的 `bridge_oneshot`）。

| 项 | 值 |
|----|-----|
| 形参 | `PK.seed[n] ‖ ADRS[32] ‖ M1[n]` → **HashF** |
| 哈希 | `Trunc_n(SHA-256(PK.seed ‖ 0*(64−n) ‖ ADRSc ‖ M1))`（全参数组 F/PRF 均 SHA-256） |
| Golden | **liboqs** `prm->h_f`（`host_liboqs_hashf.c`）；hashlib 同式辅证 |
| 实现 | 1 AIV · N× `Fips205Sha2::HashF`（`library/shared/sha2_kernel`） |
| 单用例 | `SLH_BATCH=1` |
| Batch | `SLH_BATCH=35`（统一宽度，同 SHAKE） |

```bash
SLH_PARAM=128f SLH_BATCH=1  bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=128f SLH_BATCH=35 bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=192s SLH_BATCH=35 bash run.sh -r sim -v Ascend910B4
# 六参数矩阵（先 CPU 正确性，再 SIM ticks）
bash scripts/run_six_param_oneshot_matrix.sh
# vs liboqs（CPU + 可选 SIM）
INCLUDE_SIM=1 bash scripts/run_six_param_liboqs_matrix.sh
```

端到端 SLH 见 `probe-f205-slhdsa-sha2-device`。NPU lean：`scripts/hidevlab/sha2_hash_batch_npu_lean_taskdur.sh`。
