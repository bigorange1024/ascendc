# STATUS — probe-f204-cube-keygen-device-44

| 项 | 值 |
|----|-----|
| 能力 | `C-DSA44-KEYGEN-CUBE`（**tests_ok** · CPU+SIM ACVP） |
| 路线 | cube-ntt · **1-launch MIX** `kg_fused_1`（禁 aiv-ntt；INTT=换 LUT） |
| CPU | **PASS** · ACVP tc0 pk/sk（2026-10-03） |
| SIM | **PASS** · ACVP pk/sk · Total tick **1929816**（DCCI 后） |
| 要点 | multi-launch SIM 曾 507000；融合后无 DCCI 时 t1 错；`FlushGmInt32Entire` 后双绿 |
| NPU | **PASS** · HiDevLab Ascend910B3 · ACVP · host wall_sec **3.074**（2026-10-07；`SetSysWorkspaceForce` 修复后；非 lean ΣTD） |
| 设计 | `docs/notes/F204-ML-DSA-cube-KeyGen-44-探针设计.md` |

证据：`/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_kg44_fuse_{cpu,sim_dcci}.log`

更新：2026-10-07
