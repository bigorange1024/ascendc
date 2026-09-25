# probe-f204-aiv-ntt-keygen-device

ML-DSA-87 **设备** `KeyGen_internal(ξ)`（route=**aiv-ntt**）。

| 项 | 值 |
|----|-----|
| Launch | **1** · `KERNEL_TYPE_AIV_ONLY` · `blockDim=1` |
| UB | 单 `TPipe` + `TBuf<VECCALC>` 布局 ≈**50KB**（DAV_2201 UB≈192KB） |
| GM | **仅**书挡：`DataCopy` seed→UB；算完 `DataCopy` pk/sk→GM。**计算段不碰 GM** |
| 依据 | cannbot-skills `npu-arch` + `ascendc-api-best-practices`（api-buffer / api-datacopy） |
| Golden | ACVP ML-DSA-87 tc0 |

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
