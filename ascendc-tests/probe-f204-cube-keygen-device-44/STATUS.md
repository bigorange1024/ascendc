# STATUS — probe-f204-cube-keygen-device-44

| 项 | 值 |
|----|-----|
| 能力 | `C-DSA44-KEYGEN-CUBE`（**tests_ok** · CPU+SIM ACVP） |
| 路线 | cube-ntt · **1-launch MIX** `kg_fused_1`（禁 aiv-ntt；INTT=换 LUT） |
| CPU | **PASS** · ACVP · `MULTI_INST=1/2`（串行 BAT） |
| SIM | **PASS** · ACVP pk/sk · Total tick **1929816**（DCCI 后） |
| NPU | **PASS** · HiDevLab Ascend910B3 · ACVP · `MULTI_INST=1/2/20` |
| MULTI_INST | N=1 → `blockDim=16` BAT 并行；N>1 → `blockDim=N` 每 AIC 串行 BAT |
| Pack | `KeyGenPack` 本地拼装 + DataCopy（修 NPU MI pk 槽不可见） |
| 满核 lean | §5.1 · stamp `mldsa_cube_fullchip_20261007T142902Z` · N=20 ΣTD **947.519** µs · **21108** ops/s |
| 设计 | `docs/notes/F204-ML-DSA-cube-KeyGen-44-探针设计.md` · `/opt/cursor/artifacts/mldsa-cube-mi-design.md` |

证据：`/opt/cursor/artifacts/cube_kg44_mi_npu_n1_2_20.log` · `qa/artifacts/2026-10-07-mldsa-cube-fullchip/`

更新：2026-10-07
