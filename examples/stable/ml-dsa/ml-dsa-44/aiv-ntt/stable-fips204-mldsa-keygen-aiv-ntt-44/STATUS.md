# STATUS — stable-fips204-mldsa-keygen-aiv-ntt-44

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-02 · 自 incubating `exp-fips204-mldsa-keygen-aiv-ntt-44` **复制** |
| customspec | 本目录 `*-吞吐-customspec.md` |
| baseline-registry | [`docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md) |
| 晋级计划 | [`docs/notes/F204-ML-DSA-44-65-stable晋级计划.md`](../../../../../../docs/notes/F204-ML-DSA-44-65-stable晋级计划.md) |
| Launch | 1 · `AIV_ONLY` · `blockDim=MULTI_INST` · 核内 `RUN_ITERS` |
| 写出面 | `pkLocal`+`skLocal`+`CopyWordsToGm`（无 GM 半成品读回） |
| incubating 证据 | CPU+SIM liboqs RT MI=1/2 PASS（含 sk） |
| stable CPU | **PASS** · MI=1 + MI=2（2026-10-02；工件 `/opt/cursor/artifacts/mldsa_stable_44_65_rt/`） |
| NPU | 待上机；通过前不写「真机交付齐」 |

```bash
cd examples/stable/ml-dsa/ml-dsa-44/aiv-ntt/stable-fips204-mldsa-keygen-aiv-ntt-44
MULTI_INST=1 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4
```

更新：2026-10-02（D2 CPU RT 绿）
