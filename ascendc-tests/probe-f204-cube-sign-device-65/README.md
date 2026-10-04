# probe-f204-cube-sign-device-65

ML-DSA-65 `Sign_internal` · **cube-ntt** · 1-launch MIX `sig_fused_1`（`KERNEL_TYPE_MIX_AIC_1_2` · blockDim=16）。

- 禁 aiv-ntt；INTT = 换 inverse LUT
- 参数：(k,ℓ)=(6,5) η=4 γ₁=2¹⁹ γ₂=/32 τ=49 ω=55 ĉ=48 σ=3309
- sk 批 17 → Cube 墙拆 16+1；其余墙 pad16
- Host 预扩 `A_expand.bin`（6×5）
- 承 Sign-44：CubeNtt 叶子 KeyGen-like plain inline（禁 ASCENDC_NOINLINE 压栈）

```bash
bash run.sh -r cpu -v Ascend910B4
bash run.sh -r sim -v Ascend910B4
```
