# probe-f204-aiv-ntt-author

从 `thirdparty/aiv-ntt` **抽离 ML-DSA only**（Gather + MlDsaFold23 lazy）。  
**能力**：`C-DSA-AIV-NTT`（自包含抽离）。

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

本仓改造对照已冻结：[`../frozen/frozen-probe-f204-aiv-ntt/`](../frozen/frozen-probe-f204-aiv-ntt/)（**不作为能力**）。
