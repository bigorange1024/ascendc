# probe-f204-aiv-ntt-keygen-device

ML-DSA-87 **设备** `KeyGen_internal(ξ)`（route=**aiv-ntt**）。**双核并存**，实机 A/B。

| 项 | UB 版（默认） | GM 版 |
|----|---------------|-------|
| 核名 | `aiv_mldsa_keygen_ub` | `aiv_mldsa_keygen_gm` |
| 中间态 | `TBuf` ≈50KB / 192KB；计算段零 GM | workspace GM spill + 栈热 poly |
| 选择 | `KEYGEN_MEM=ub`（默认） | `KEYGEN_MEM=gm` |

```bash
# 正确性（默认 UB）
bash run.sh -r cpu -v Ascend910B4
KEYGEN_MEM=gm bash run.sh -r cpu -v Ascend910B4

SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
KEYGEN_MEM=gm SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4

# 实机（有卡时）
KEYGEN_MEM=ub  bash run.sh -r npu -v Ascend910B4   # 若开放 npu
KEYGEN_MEM=gm  bash run.sh -r npu -v Ascend910B4
```

SIM tick 仅作量级参考；**GM vs UB 搬运开销以实机为准**。
