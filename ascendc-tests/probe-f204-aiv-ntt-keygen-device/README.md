# probe-f204-aiv-ntt-keygen-device

ML-DSA-87 **设备** `KeyGen_internal(ξ)`（route=**aiv-ntt** · **Gather NTT/INTT**）。

| 项 | 值 |
|----|-----|
| 核名 | `aiv_mldsa_keygen_gm`（默认）· `aiv_mldsa_keygen_ub`（同 Gather，入口兼容） |
| NTT | Gather 正向 + Gather-INTT（融 f=41978）；**非标量** |
| Launch | 1 · AIV_ONLY · blockDim=1 |

```bash
# 默认 Gather gm
bash run.sh -r cpu -v Ascend910B4
bash run.sh -r sim -v Ascend910B4

# 入口名 ub（实现同 gm Gather）
KEYGEN_MEM=ub bash run.sh -r cpu -v Ascend910B4
```
