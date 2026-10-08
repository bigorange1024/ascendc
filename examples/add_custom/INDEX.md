# add_custom — CANN AscendC 环境冒烟

**角色**：平台 Add 算子样例，用于验证 CANN / NPU / `run.sh -r npu` 通路。  
**非** PQC 交付算子；交付见 [`../stable/`](../stable/INDEX.md)。

```bash
cd examples/add_custom
bash run.sh -r npu -v Ascend910B3   # 期望 [SUCCESS] output matches golden
```

详见 [`RUN.md`](RUN.md)。
