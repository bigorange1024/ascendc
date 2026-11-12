# ML-DSA-87 Sign 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **Sign-87 EXHAUST → 转 KeyGen-87**

---

## 终态一句话

ΣTD₀=**3202.619 µs**。墙 **ExpandA+mul≈1852µs（57.8%e2e · 父 93.5%）**。  
继承 ExpandA 死路 → **EXHAUST**（未 P3-S）。墙序近 65、异于 44。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| B00 | ΣTD₀=3202.619；matvec_ExpandA 61.8% |
| B01 | ExpandA+mul **93.5%** 父 · **57.8%e2e**；INTT+Decompose 6.5%；**EXHAUST_expandA_known_dead_ends** |

下一：**KeyGen-87 B00**。

---

## RG

`docs/specs/reasoning-graphs/rg-950-mldsa87-sign-aiv-mi1.yaml`
