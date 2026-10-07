# STATUS — probe-f204-cube-keygen-device-65

| 项 | 值 |
|----|-----|
| 能力 | `C-DSA65-KEYGEN-CUBE`（**tests_ok** · CPU+SIM ACVP） |
| 路线 | cube-ntt · 1-launch MIX `kg_fused_1`（禁 aiv-ntt；η=4 · (6,5)） |
| CPU | **PASS** · ACVP tc0 pk/sk 1952/4032 |
| SIM | **PASS** · tick **3045077** |
| 要点 | 全 AIV `FlushAivEntireDataCache` 相位墙（仅 lead flush 不足） |
| NPU | **PASS** · HiDevLab Ascend910B3 · ACVP · host wall_sec **2.867**（2026-10-07；`SetSysWorkspaceForce` 修复后；非 lean ΣTD） |
| 设计 | `docs/notes/F204-ML-DSA-cube-KeyGen-65-87-参数影响.md` |

证据：`/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_kg65_fuse_{cpu,sim}.log`

更新：2026-10-07
