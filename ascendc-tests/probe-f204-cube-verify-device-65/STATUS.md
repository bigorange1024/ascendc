# STATUS — probe-f204-cube-verify-device-65

| 项 | 值 |
|----|----|
| 能力 | `C-DSA65-VERIFY-CUBE` · **CPU+SIM ACVP PASS**（accept+reject） |
| 参数 | (6,5) τ=49 β=196 γ₁=2¹⁹ γ₂=/32 σ=3309 pk=1952 ĉ=48 |
| 向量 | ACVP ML-DSA-65 SigVer internal tg10 · accept tc139 + reject tc136 |
| Launch | 1 · `MIX_AIC_1_2` · blockDim=16 · `ver_fused_1` |
| Cube 墙 | 4（NTT z ℓ=5 / NTT c / NTT t1 k=6 / INTT w） |
| CPU accept | **PASS**（wall≈22.2s · tc139） |
| CPU reject | **PASS**（wall≈18.0s · tc136） |
| SIM accept | tick **2897088** **PASS**（wall≈554s） |
| SIM reject | tick **2530317** **PASS**（wall≈436s） |
| 禁 | aiv-ntt；硬套 44 /88 UseHint；examples/ Write |
| NPU | **FAIL** · HiDevLab Ascend910B3 · `aclError:507057`（SynchronizeStream）· ok=0xFFFFFFFF · host wall_sec **4.869**（2026-10-07） |
| 备注 | 承 44：Cube 叶子 inline；Host `A_expand.bin`；早拒 SyncAll 同退 |
| 日志 | `/opt/cursor/artifacts/cube-verify-65-cpu-accept.log` · `…-cpu-reject.log` · `…-sim-accept.log` · `…-sim-reject.log` |

更新：2026-10-07
