# probe-f204-cube-intt-author

从 `probe-f204-cube-ntt-author` **派生的 ML-DSA cube-INTT** 探针（q=8380417）。  
**能力**：`C-DSA-CUBE-INTT`（W1 · `T-MLDSA-CUBE-KEYGEN-WAVE`）  
**假说**：同一 `ProcessDsaTilePipeline` + **只换 inverse BAT LUT**（计算过程不换）。用户 2026-10-03 钉死。  
**自包含**：禁止 `#include` / 运行时引用 `aiv-ntt` 与仓库根 `thirdparty/`。

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
# 可选：PQC_BATCH=16
```

同源正向：[`../probe-f204-cube-ntt-author/`](../probe-f204-cube-ntt-author/)。  
对照（非依赖）：[`../probe-f204-aiv-ntt-intt-gather/`](../probe-f204-aiv-ntt-intt-gather/)。
