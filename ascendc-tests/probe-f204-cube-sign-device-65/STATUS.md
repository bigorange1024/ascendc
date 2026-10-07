# STATUS — probe-f204-cube-sign-device-65

| 项 | 值 |
|----|----|
| 能力 | `C-DSA65-SIGN-CUBE` · **CPU+SIM ACVP PASS** |
| 参数 | (6,5) η=4 τ=49 β=196 γ₁=2¹⁹ γ₂=/32 σ=3309 |
| SIM | Total tick **4187034** · wall≈730s |
| NPU | **PASS** · HiDevLab Ascend910B3 · ACVP · host wall_sec **3.275**（2026-10-07；`SetSysWorkspaceForce` 修复后；非 lean ΣTD） |
| 备注 | sk 用 s1/s2/t0 三堵墙；禁拼批 16+1（SIM z 错） |

更新：2026-10-07
