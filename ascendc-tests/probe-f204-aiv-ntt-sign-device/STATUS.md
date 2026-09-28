# STATUS — probe-f204-aiv-ntt-sign-device

| 项 | 值 |
|----|-----|
| capability | `C-DSA87-SIGN-INTERNAL` · S3 Device 标量 |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` · GM path |
| Host CPU | **PASS**（device 核 CPU 孪生 · ACVP tg12 tcId=166 · sig 4627B · 2026-09-28） |
| SIM | **PASS** · Total tick **7717167**（同向量 · wall ≈1074s） |
| aiv-ntt (S4) | **队首下一刀** |
| 升 Γ | 否 |
| 对照 | KeyGen device SIM ≈ 4.85M tick；Sign 更高属预期（rejection） |

更新：2026-09-28
