# probe-f204-aiv-ntt-rounding — C-DSA-ROUNDING Host

**CT**：`T-MLDSA-87-SIGN` · route=aiv-ntt · head=`C-DSA-ROUNDING`  
**范围**：Power2Round / Decompose / HighBits / LowBits / MakeHint / UseHint（γ₂=(q−1)/32）

## 跑法

```bash
bash ascendc-tests/probe-f204-aiv-ntt-rounding/run.sh
```

## 证据

- 共享库：`library/shared/f204_rounding/`
- Python golden：`golden_rounding.py`
- C++ × pqcrystals ML-DSA-87 vendor `rounding.c`（经 keygen-host vendor）×2e4 随机 + 固定格点
