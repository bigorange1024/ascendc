# STATUS — probe-f204-cube-keygen-device-87

| 项 | 值 |
|----|-----|
| 能力 | `C-DSA87-KEYGEN-CUBE`（**tests_ok** · CPU+SIM ACVP） |
| 路线 | cube-ntt · 1-launch MIX `kg_fused_1`（禁 aiv-ntt；η=2 · (8,7)） |
| CPU | **PASS** · ACVP tc0 pk/sk 2592/4896 |
| SIM | **PASS** · tick **4796382** |
| NPU | **FAIL** · HiDevLab Ascend910B3 · `aclError:507057`（SynchronizeStream）· pk/sk 全 0 · host wall_sec **4.857**（2026-10-07） |
| 设计 | `docs/notes/F204-ML-DSA-cube-KeyGen-65-87-参数影响.md` |

证据：`/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_kg87_fuse_{cpu,sim}.log`

更新：2026-10-07
