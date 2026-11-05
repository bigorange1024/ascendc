# STATUS — stable-fips204-mldsa-sign-aiv-ntt-44

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-02 · 自 incubating `exp-fips204-mldsa-sign-aiv-ntt-44` **复制** |
| customspec | 本目录 `*-吞吐-customspec.md` |
| baseline-registry | [`docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md`](../../../../../../docs/specs/fips204-mldsa44-aiv-ntt-baseline-registry.md) |
| 晋级计划 | [`docs/notes/F204-ML-DSA-44-65-stable晋级计划.md`](../../../../../../docs/notes/F204-ML-DSA-44-65-stable晋级计划.md) |
| Launch | 1 · `AIV_ONLY` · `blockDim=MULTI_INST` · 核内 `RUN_ITERS` |
| 写出面 | `PackSig`/`PolyZPack` 仍标量 `__gm__ uint8`（incubating MI=2 SIM 已绿；改 DataCopy 另立命题） |
| incubating 证据 | CPU+SIM liboqs RT MI=1/2 PASS |
| stable CPU | **PASS** · MI=1 + MI=2（2026-10-02） |
| NPU | Ascend950PR：见下「950PR Wire V2 Decompose」 |

```bash
cd examples/stable/ml-dsa/ml-dsa-44/aiv-ntt/stable-fips204-mldsa-sign-aiv-ntt-44
MULTI_INST=1 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4
```

更新：2026-10-02（D2 CPU RT 绿）

## NPU MULTI_INST PackSig（2026-10-07）

- 病根：`PackSig`/w1 标量 `__gm__ uint8` 写在 N≥4 丢颗粒（同 KeyGen pk）。
- 修法：本地 `sigLocal`/`w1packed` + `CopyWordsToGm`；Host `kSigBytesAligned` 步长。
- 复验：HiDevLab Ascend910B3 · `MULTI_INST=1/4/40` · `SIGN_NTT=aiv` · **PASS**。

## Ascend950PR Wire V2 Decompose（2026-11-05）

- 病根：**非** KEM Fix-D1。`InttPreReduce32CaddqDecompose` 内向量 `MlDsaDecompose` 在 950PR 系统性错（`RUN_ITERS=2` / 显式 warm-up 仍 FAIL；仅换该出口→标量即 PASS）。`InttAdd/Sub/Post` 可保留。
- 修法：`Reduce32ThenInvNtt` + 标量 `Caddq`/`Decompose`；同修 44/65/87 aiv-ntt 与 aiv-ntt-shard sign/verify。
- 复验：HiDevLab Ascend950PR_9599 · CANN 9.1 · `ONLY=dsa-sign-aiv-44` **PASS**；`dsa-verify-aiv-44` / `dsa-sign-aiv-65` **PASS**。
