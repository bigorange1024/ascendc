# probe-f204-aiv-ntt-intt-gather

ML-DSA Gather-INTT（q=8380417）+ **融合末乘 f**（无独立 N-pass）。  
能力候选：`C-DSA-AIV-INTT`。设计见 [`docs/notes/F204-ML-DSA-Gather-INTT-融合末乘实验.md`](../../docs/notes/F204-ML-DSA-Gather-INTT-融合末乘实验.md)。

```bash
# Step A（run.sh 内也会跑）
python3 scripts/prove_fuse_scale.py

bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

Golden：Dilithium `invntt_tomont` ∘ `caddq`。核内禁止 `for j in 0..255 mont(f*a[j])`。
