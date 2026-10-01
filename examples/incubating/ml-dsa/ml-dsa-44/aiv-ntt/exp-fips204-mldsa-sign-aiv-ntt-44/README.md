# ML-DSA-44 Sign_internal · incubating aiv-ntt

吞吐口径见 `*-吞吐-customspec.md`。

```bash
# 正确性
bash run.sh -r cpu -v Ascend910B4

# 上机吞吐（1 launch × 1000）
MULTI_INST=1  RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
MULTI_INST=40 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
```
