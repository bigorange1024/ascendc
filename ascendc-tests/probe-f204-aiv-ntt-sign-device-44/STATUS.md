# STATUS — sign-device-44

| 项 | 值 |
|----|-----|
| 能力 | `C-DSA44-SIGN-INTERNAL` Device |
| 参数 | (4,4) η=2 τ=39 β=78 γ₁=2¹⁷ γ₂=/88=95232 ω=80 ĉ=32 sk=2560 σ=2420 · POLYZ=576 · POLYW1=192 |
| ACVP | ML-DSA-44 · internal · det · tg8 tcId=106 |
| SIGN_NTT | **aiv**（默认；Gather fwd+INTT；Decompose 标量 /88） |
| Host CPU | **PASS**（2026-09-30） |
| SIM | **PASS** · Total tick **6732003** |
| NPU | **PASS** · HiDevLab Ascend910B3 · host wall_sec **2.865**（2026-10-07；非 lean ΣTD） |
| 证据 | `/opt/cursor/artifacts/sign-device-44-cpu.log` · `sign-device-44-sim.log` |
| 升 Γ | 否 |
| 禁令 | 未改 87/65 sign-device；未改 examples/ |

备注：Wire V2 向量 `MlDsaDecompose` 原为 γ₂=/32；本探针 INTT 后接标量 `/88` Decompose（勿硬套 640/128 packing）。

更新：2026-10-07
