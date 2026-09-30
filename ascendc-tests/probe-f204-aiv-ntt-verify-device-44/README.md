# probe-f204-aiv-ntt-verify-device-44

ML-DSA-44 **设备** `Verify_internal`（Alg.8 · 1-launch AIV_ONLY · **GM workspace**）。

| 项 | 值 |
|----|-----|
| capability | `C-DSA44-VERIFY-INTERNAL` · Device |
| NS | `mldsa44_verify_device` |
| 核名 | `aiv_mldsa_verify_gm` |
| 参数 | \((k,\ell)=(4,4)\) · η=2 · τ=39 · β=78 · γ₁=2¹⁷ · γ₂=(q−1)/88 · ω=80 · ĉ=32 · pk=1312 · σ=2420 · POLYZ=576 · POLYW1=192 |
| 算法 | 对齐 Host `probe-f204-aiv-ntt-verify-host-44` / ACVP tg8（internal · det） |
| NTT | 默认 `VERIFY_NTT=aiv`（Gather fwd+INTT + **标量** UseHint /88，对齐 65 E2 语义）；`scalar` 为 A/B |
| vendor | 自 `probe-f204-aiv-ntt-sign-device-44/vendor`（/88 modular）拷贝 |
| I/O | `pk`(1312) `sig`(2420) `msg` `mlen`(4B LE) → `ok.bin`(4B LE：0=accept，1=reject) |
| 向量 | 默认首个 **accept**（tc108）；`VERIFY_TC=reject` / `gen_data.py --reject`（tc106） |
| 禁 | 改 87/65 `verify-device*`；硬套 Wire V2 /32 Decompose；升 Γ / incubating/stable |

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
