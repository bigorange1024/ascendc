# STATUS — probe-f204-aiv-ntt-verify-device-65

| 项 | 值 |
|----|-----|
| capability | `C-DSA65-VERIFY-INTERNAL` · Device 1-launch · 默认对齐 87 **E2**（Gather + UseHint fuse） |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` |
| 参数 | \((k,\ell)=(6,5)\) · pk=1952 · σ=3309 · ĉ=48 · ω=55 · τ=49 · β=196 · γ₁=2¹⁹ · γ₂=(q−1)/32 |
| 默认 | `VERIFY_NTT=aiv` · `VERIFY_EXP=baseline` |
| 向量 | ACVP ML-DSA-65 SigVer internal **tg10** · accept tc139 + reject tc136 |
| CPU | accept **PASS**（wall≈12.5s）· reject **PASS**（wall≈12.0s） |
| SIM accept | tick **3433926** **PASS**（wall≈692s） |
| SIM reject | tick **3123639** **PASS**（wall≈548s） |
| NPU accept | **PASS** · HiDevLab Ascend910B3 · host wall_sec **3.067**（2026-10-07；非 lean ΣTD） |
| 升 Γ / incubating | **否** |
| CT | `T-MLDSA-65-VERIFY` · Device 探针 |
| 禁 | 改 `probe-f204-aiv-ntt-verify-device/`（87）；改参冒充 |
| 日志 | `/opt/cursor/artifacts/verify-device-65-cpu.log` · `verify-device-65-sim.log` |

更新：2026-10-07
