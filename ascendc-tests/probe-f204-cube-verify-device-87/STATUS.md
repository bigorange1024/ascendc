# STATUS — probe-f204-cube-verify-device-87

| 项 | 值 |
|----|----|
| 能力 | `C-DSA87-VERIFY-CUBE` · **CPU+SIM ACVP PASS**（accept+reject） |
| 参数 | (8,7) τ=60 β=120 γ₁=2¹⁹ γ₂=/32 σ=4627 pk=2592 ĉ=64 |
| 向量 | ACVP ML-DSA-87 SigVer internal tg12 · accept tc169 + reject tc166 |
| Launch | 1 · `MIX_AIC_1_2` · blockDim=16 · `ver_fused_1` |
| Cube 墙 | 4（NTT z ℓ=7 / NTT c / NTT t1 k=8 / INTT w） |
| CPU accept | **PASS**（wall≈22.6s · tc169） |
| CPU reject | **PASS**（wall≈18.0s · tc166） |
| SIM accept | tick **3548417** **PASS**（wall≈608s） |
| SIM reject | tick **3488891** **PASS**（wall≈613s） |
| 禁 | aiv-ntt；硬套 44 /88 UseHint；examples/ Write |
| NPU | **FAIL** · HiDevLab Ascend910B3 · `aclError:507057`（SynchronizeStream）· ok=0xFFFFFFFF · host wall_sec **4.862**（2026-10-07） |
| 备注 | 承 65：/32 UseHint；Host `A_expand.bin`；早拒 SyncAll 同退 |
| 日志 | `/opt/cursor/artifacts/cube-verify-87-cpu-accept.log` · `…-cpu-reject.log` · `…-sim-accept.log` · `…-sim-reject.log` |

更新：2026-10-07
