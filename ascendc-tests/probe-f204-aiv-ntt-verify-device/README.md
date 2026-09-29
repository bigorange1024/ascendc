# probe-f204-aiv-ntt-verify-device

ML-DSA-87 **设备** `Verify_internal`（Alg.8 · 1-launch AIV_ONLY · **GM workspace**）。

| 项 | 值 |
|----|-----|
| 核名 | `aiv_mldsa_verify_gm` |
| 算法 | 对齐 Host `vendor_verify_internal.c` / pqcrystals / ACVP tg12 |
| NTT | 默认 `VERIFY_NTT=aiv`（Gather fwd+INTT + V3b INTT-exit UseHint fuse）；`scalar` 为 A/B |
| I/O | `pk`(2592) `sig`(4627) `msg` `mlen`(4B LE) → `ok.bin`(4B LE：0=accept，1=reject) |
| 向量 | 默认首个 **accept**；`VERIFY_TC=reject` / `gen_data.py --reject` |

```bash
# 默认 = aiv NTT · accept 向量
bash run.sh -r cpu -v Ascend910B4

# reject 向量
VERIFY_TC=reject bash run.sh -r cpu -v Ascend910B4

# A/B 标量对照（非默认）
VERIFY_NTT=scalar bash run.sh -r cpu -v Ascend910B4
```

输入：`input/{pk,sig,msg,mlen,expect_ok}.bin`；对拍 `output/ok.bin` ↔ `expect_ok.bin`。
