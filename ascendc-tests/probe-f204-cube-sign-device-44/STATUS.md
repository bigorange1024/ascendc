# STATUS — probe-f204-cube-sign-device-44

| 项 | 值 |
|----|----|
| 能力 | `C-DSA44-SIGN-CUBE` · **CPU+SIM ACVP PASS** |
| 参数 | (4,4) η=2 τ=39 β=78 γ₁=2¹⁷ γ₂=/88 σ=2420 |
| SIM | Total tick **7468511** · wall≈1616s |
| NPU | **FAIL** · HiDevLab Ascend910B3 · `aclError:507057`（SynchronizeStream）· sig 全 0 · host wall_sec **4.055**（2026-10-07） |
| 备注 | Cube 叶子须 KeyGen-like inline；ASCENDC_NOINLINE 致 SIM 首墙挂死 |

更新：2026-10-07
