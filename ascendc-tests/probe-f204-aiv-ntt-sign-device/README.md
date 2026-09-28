# probe-f204-aiv-ntt-sign-device

ML-DSA-87 **设备** `Sign_internal`（route=**aiv-ntt** · 1-launch AIV_ONLY 标量 · **GM workspace**）。

| 项 | 值 |
|----|-----|
| 核名 | `aiv_mldsa_sign_gm` |
| 算法 | 对齐 Host `vendor_signature_internal.c` / ACVP |
| 里程碑 | CPU 门禁 · 1 向量（tg12 首 tc · deterministic rnd=0） |

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

输入：`input/{sk,msg,rnd,mlen}.bin`；对拍 `output/sig.bin` ↔ `input/sig_golden.bin`。
