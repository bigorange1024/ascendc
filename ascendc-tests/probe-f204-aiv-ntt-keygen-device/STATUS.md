# STATUS — probe-f204-aiv-ntt-keygen-device

| 项 | 值 |
|----|-----|
| 能力 | `C-DSA87-KEYGEN` 设备证据（route=aiv-ntt） |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` |
| 实现 | 标量 KeyGen_internal（设备 SHAKE + 标量 NTT）；**非** Gather aiv-ntt 性能终态 |
| Host CPU | **PASS**（ACVP tc0 pk/sk） |
| SIM | **PASS** · Total tick **4798114**（wall ≈975s · Ascend910B4 SIM_DIRECT） |
| Golden | ACVP ML-DSA-87 首向量 |
| 升 Γ | 否（retrospective；标量 bring-up） |

对照：ML-KEM-1024 aiv KeyGen SIM ≈1.36M；本标量 DSA KeyGen ≈4.80M（≈3.5×），与 liboqs DSA/KEM KeyGen 墙钟比 ≈3.7–3.9× 同量级（实现路径不同，勿直接当性能终态）。

更新：2026-09-25
