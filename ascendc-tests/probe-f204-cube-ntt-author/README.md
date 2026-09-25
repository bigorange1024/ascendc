# probe-f204-cube-ntt-author

从 `thirdparty/cann-ntt` **抽离 ML-DSA cube-ntt**（q=8380417，3-digit BAT / `ProcessDsaTilePipeline`）。  
**能力**：`C-DSA-CUBE-NTT`  
**自包含**：核源码与 gen/compare 脚本均在本目录；**禁止** `#include` / 运行时引用仓库根 `thirdparty/`。

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

同源 AIV 能力：[`../probe-f204-aiv-ntt-author/`](../probe-f204-aiv-ntt-author/)。
