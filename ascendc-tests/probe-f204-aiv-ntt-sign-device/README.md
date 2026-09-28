# probe-f204-aiv-ntt-sign-device

ML-DSA-87 **设备** `Sign_internal`（route=**aiv-ntt** · 1-launch AIV_ONLY · **GM workspace**）。

| 项 | 值 |
|----|-----|
| 核名 | `aiv_mldsa_sign_gm` |
| 算法 | 对齐 Host `vendor_signature_internal.c` / ACVP |
| NTT | 默认 `SIGN_NTT=aiv`：**Gather 正向 + Gather-INTT（融 f）**；点积仍标量 |
| A/B | `SIGN_NTT=scalar` 复现 S3 标量路径 |
| 里程碑 | S4+：CPU+SIM · ACVP tg12 tc166 · deterministic rnd=0 |

```bash
# 默认 = aiv fwd + Gather-INTT
bash run.sh -r cpu -v Ascend910B4
bash run.sh -r sim -v Ascend910B4

# 调试对照（非默认）
SIGN_NTT=scalar bash run.sh -r cpu -v Ascend910B4
```

输入：`input/{sk,msg,rnd,mlen}.bin`；对拍 `output/sig.bin` ↔ `input/sig_golden.bin`。  
aiv 表：host 预填 `workspace[kWsAivRoots/Map + kWsAivInttRoots/Scale/Map]`（vendored from author + intt-gather）。
