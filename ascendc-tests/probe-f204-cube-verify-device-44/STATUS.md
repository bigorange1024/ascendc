# STATUS — probe-f204-cube-verify-device-44

| 项 | 值 |
|----|----|
| 能力 | `C-DSA44-VERIFY-CUBE` · **CPU+SIM ACVP PASS**（accept+reject） |
| 参数 | (4,4) τ=39 β=78 γ₁=2¹⁷ γ₂=/88 σ=2420 pk=1312 |
| 向量 | ACVP ML-DSA-44 SigVer internal tg8 · accept tc108 + reject tc106 |
| Launch | 1 · `MIX_AIC_1_2` · blockDim=16 · `ver_fused_1` |
| Cube 墙 | 4（NTT z / NTT c / NTT t1 / INTT w） |
| CPU accept | **PASS**（wall≈22.3s · tc108） |
| CPU reject | **PASS**（wall≈17.8s · tc106） |
| SIM accept | tick **2106910** **PASS**（wall≈361s） |
| SIM reject | tick **2329598** **PASS**（wall≈403s） |
| 禁 | aiv-ntt；硬套 /32 UseHint；examples/ Write |
| NPU | **FAIL** · HiDevLab Ascend910B3 · `aclError:507057`（SynchronizeStream）· ok=0xFFFFFFFF · host wall_sec **3.864**（2026-10-07） |
| 备注 | Cube 叶子须 KeyGen-like inline；Host `A_expand.bin`；早拒 SyncAll 同退 |
| 日志 | `/opt/cursor/artifacts/cube-verify-44-cpu-accept.log` · `…-cpu-reject.log` · `…-sim-accept.log` · `…-sim-reject.log` |

更新：2026-10-07
