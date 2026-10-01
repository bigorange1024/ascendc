# exp-fips204-mldsa-verify-aiv-ntt-44

ML-DSA-44 verify · incubating · `MULTI_INST` × `RUN_ITERS` 吞吐。

```bash
MULTI_INST=1  RUN_ITERS=1    bash run.sh -r cpu -v Ascend910B4
MULTI_INST=1  RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
MULTI_INST=40 RUN_ITERS=1000 bash run.sh -r npu -v Ascend910B3
```
