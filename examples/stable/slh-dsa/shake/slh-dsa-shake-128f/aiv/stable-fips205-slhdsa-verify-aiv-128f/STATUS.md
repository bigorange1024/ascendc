# STATUS — stable-fips205-slhdsa-verify-aiv-128f

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 `probe-f205-slhdsa-shake-device` 薄晋级 |
| 参数 | SLH-DSA-SHAKE-128f |
| 算子 | verify |
| Launch | AIV_ONLY · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=1`；满核 `MULTI_INST=40` |
| Golden | liboqs |

```bash
cd examples/stable/slh-dsa/shake/slh-dsa-shake-128f/aiv/stable-fips205-slhdsa-verify-aiv-128f
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
ASCENDC_CASE_SUPPORTS_NPU=1 MULTI_INST=1 bash run.sh -r npu -v Ascend910B4
ASCENDC_CASE_SUPPORTS_NPU=1 MULTI_INST=40 bash run.sh -r npu -v Ascend910B4
```
