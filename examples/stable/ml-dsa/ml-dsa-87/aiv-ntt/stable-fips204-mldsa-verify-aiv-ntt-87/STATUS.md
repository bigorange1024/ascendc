# STATUS — stable-fips204-mldsa-verify-aiv-ntt-87

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-02 · 自 incubating `exp-fips204-mldsa-verify-aiv-ntt-87` **复制** |
| customspec | 本目录 `*-吞吐-customspec.md` |
| baseline-registry | [`docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md) |
| 晋级计划 | [`docs/notes/F204-ML-DSA-44-65-stable晋级计划.md`](../../../../../../docs/notes/F204-ML-DSA-44-65-stable晋级计划.md) |
| Launch | 1 · `AIV_ONLY` · `blockDim=MULTI_INST` · 核内 `RUN_ITERS` |
| 写出面 | `WriteOk`→`CopyWordsToGm`；`kOkStrideBytes=32`；Host pack；含 reject |
| incubating 证据 | CPU+SIM liboqs RT MI=1/2 PASS（含 reject） |
| stable CPU | **PASS** · MI=1 + MI=2（含 reject；2026-10-02） |
| NPU | 待上机 |

```bash
cd examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-verify-aiv-ntt-87
MULTI_INST=1 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4
VERIFY_TC=reject MULTI_INST=2 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4
```

更新：2026-10-02（D4 CPU RT 绿）
