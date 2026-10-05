# probe-f204-cube-verify-device-65

ML-DSA-65 `Verify_internal` · **cube-ntt** · 1-launch MIX `ver_fused_1`（`KERNEL_TYPE_MIX_AIC_1_2` · blockDim=16）。

```bash
bash run.sh -r cpu -v Ascend910B4
VERIFY_TC=reject bash run.sh -r cpu -v Ascend910B4
# SIM（长）：bash run.sh -r sim -v Ascend910B4   # budget=3600
```

禁 aiv-ntt；INTT = CubeNtt + inverse LUT；UseHint γ₂=/32（禁套 44 /88）。详见 `STATUS.md`。
