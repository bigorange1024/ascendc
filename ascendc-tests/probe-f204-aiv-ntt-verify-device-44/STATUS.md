# STATUS — probe-f204-aiv-ntt-verify-device-44

| 项 | 值 |
|----|-----|
| capability | `C-DSA44-VERIFY-INTERNAL` · Device 1-launch · 默认对齐 65 **E2**（Gather + UseHint；**/88 标量**） |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` |
| NS | `mldsa44_verify_device` |
| 参数 | \((k,\ell)=(4,4)\) · η=2 · τ=39 · β=78 · γ₁=2¹⁷ · γ₂=(q−1)/88=95232 · ω=80 · ĉ=32 · pk=1312 · σ=2420 · POLYZ=576 · POLYW1=192 |
| 默认 | `VERIFY_NTT=aiv` · `VERIFY_EXP=baseline` |
| 向量 | ACVP ML-DSA-44 SigVer internal **tg8** · accept tc108 + reject tc106 |
| CPU accept | **PASS**（wall≈9.3s · tc108） |
| CPU reject | **PASS**（wall≈8.9s · tc106） |
| SIM accept | tick **2102017** **PASS**（wall≈372s） |
| SIM reject | tick **2320635** **PASS**（wall≈436s） |
| NPU accept | **PASS** · HiDevLab Ascend910B3 · host wall_sec **3.267**（2026-10-07；非 lean ΣTD） |
| 升 Γ / incubating | **否** |
| CT | `T-MLDSA-44-VERIFY` · Device 探针 |
| 禁 | 改 `probe-f204-aiv-ntt-verify-device/`（87）与 `-65`；硬套 Wire V2 /32 Decompose；改参冒充 |
| 日志 | `/opt/cursor/artifacts/verify-device-44-cpu.log` · `verify-device-44-cpu-reject.log` · `verify-device-44-sim.log` · `verify-device-44-sim-reject.log` |

更新：2026-10-07
