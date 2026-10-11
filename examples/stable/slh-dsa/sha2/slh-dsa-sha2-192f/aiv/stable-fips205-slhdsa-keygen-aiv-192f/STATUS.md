# STATUS — stable-fips205-slhdsa-keygen-aiv-192f

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 `probe-f205-slhdsa-sha2-device` **薄晋级**（同日 exp→stable） |
| 参数 | SLH-DSA-SHA2-192f |
| 算子 | keygen |
| Launch | AIV_ONLY · `blockDim=MULTI_INST` · 每 AIV 1 份完整用例 |
| 默认 | `MULTI_INST=1`；满核 `MULTI_INST=40` |
| 哈希 | `library/shared/sha2_kernel`（ADRSc / state_seeded；默认标量 HashF） |
| Golden | liboqs `slh_*_internal`（sha2） |
| SIM | 门禁放宽为 **CPU+NPU**（Sign/Verify SIM 极重） |

```bash
cd examples/stable/slh-dsa/sha2/slh-dsa-sha2-192f/aiv/stable-fips205-slhdsa-keygen-aiv-192f
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
ASCENDC_CASE_SUPPORTS_NPU=1 MULTI_INST=1 bash run.sh -r npu -v Ascend910B4
ASCENDC_CASE_SUPPORTS_NPU=1 MULTI_INST=40 bash run.sh -r npu -v Ascend910B4
```
