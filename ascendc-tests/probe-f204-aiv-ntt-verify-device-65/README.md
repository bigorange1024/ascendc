# probe-f204-aiv-ntt-verify-device-65

ML-DSA-65 **设备** `Verify_internal`（Alg.8 · 1-launch AIV_ONLY · **GM workspace**）。

| 项 | 值 |
|----|-----|
| capability | `C-DSA65-VERIFY-INTERNAL` · Device |
| 核名 | `aiv_mldsa_verify_gm` |
| 参数 | \((k,\ell)=(6,5)\) · pk=1952 · σ=3309 · ĉ=48 · ω=55 · τ=49 · β=196 · γ₁=2¹⁹ · γ₂=(q−1)/32 |
| 算法 | 对齐 Host `probe-f204-aiv-ntt-verify-host-65` / ACVP tg10（internal） |
| NTT | 默认 `VERIFY_NTT=aiv`（Gather fwd+INTT + UseHint fuse，对齐 87 E2）；`scalar` 为 A/B |
| vendor | 自 `probe-f204-aiv-ntt-sign-device-65/vendor`（MODE=3 · q/n 表）拷贝 |
| I/O | `pk`(1952) `sig`(3309) `msg` `mlen`(4B LE) → `ok.bin`(4B LE：0=accept，1=reject) |
| 向量 | 默认首个 **accept**；`VERIFY_TC=reject` / `gen_data.py --reject` |
| 禁 | 改 87 `verify-device/`；升 Γ / incubating/stable |

```bash
# 默认 = aiv NTT · accept 向量
bash run.sh -r cpu -v Ascend910B4
bash run.sh -r sim -v Ascend910B4

# reject 向量
VERIFY_TC=reject bash run.sh -r cpu -v Ascend910B4

# A/B 标量对照（非默认）
VERIFY_NTT=scalar bash run.sh -r cpu -v Ascend910B4
```

输入：`input/{pk,sig,msg,mlen,expect_ok}.bin`；对拍 `output/ok.bin` ↔ `expect_ok.bin`。
