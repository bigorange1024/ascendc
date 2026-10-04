# probe-f204-cube-sign-device-87

ML-DSA-87 `Sign_internal` · **cube-ntt** · 1-launch MIX `sig_fused_1`。

- 禁 aiv-ntt；INTT = 换 inverse LUT
- 参数：(k,ℓ)=(8,7) η=2 γ₁=2¹⁹ γ₂=/32 τ=60 ω=75 ĉ=64 σ=4627
- sk：s1/s2/t0 三堵独立墙（7/8/8）；承 Sign-65 教训（禁拼批 >16）
- Cube 叶子 KeyGen-like plain inline（承 Sign-44）

```bash
bash run.sh -r cpu -v Ascend910B4
bash run.sh -r sim -v Ascend910B4
```
