# probe-f204-aiv-ntt-keygen-device

ML-DSA-87 **设备** `KeyGen_internal(ξ)` 探针（route=**aiv-ntt**）。

| 项 | 值 |
|----|-----|
| Launch | **1** · `KERNEL_TYPE_AIV_ONLY` · `blockDim=1` |
| 实现 | 标量 Dilithium（设备 SHAKE + 标量 NTT）；**非** Gather aiv-ntt 性能终态 |
| 目的 | 拿到 **整包 KeyGen SIM Total tick**（对照 Host ACVP / KEM KeyGen） |
| Golden | ACVP ML-DSA-87 首向量 |

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
