# probe-f204-aiv-ntt-arith-vec

ML-DSA Z_q **算术微探针**：`Reduce32` / `Caddq` / `PointwiseMont(+Reduce32)` 的 **scalar vs vector** A/B。  
计划见 [`docs/notes/F204-ML-DSA-向量与标量改造实验计划.md`](../../docs/notes/F204-ML-DSA-向量与标量改造实验计划.md)。

```bash
# W1 Reduce32
ARITH_OP=reduce32 ARITH_IMPL=scalar bash run.sh -r cpu -v Ascend910B4
ARITH_OP=reduce32 ARITH_IMPL=vector bash run.sh -r cpu -v Ascend910B4
ARITH_OP=reduce32 ARITH_IMPL=scalar SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
ARITH_OP=reduce32 ARITH_IMPL=vector SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4

# W1 Caddq（同上换 ARITH_OP=caddq）
# W2 Pointwise（ARITH_OP=pointwise；vector 路径为 V2-B：标量 mont + 向量 Reduce32）
```

环境变量：`ARITH_OP` · `ARITH_IMPL` · `ARITH_REPEATS`（默认 64）· `F204_ARITH_SEED`。
