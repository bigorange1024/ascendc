# ML-DSA-44 KeyGen 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **KeyGen-44 EXHAUST → 转 Verify-44**

---

## 终态一句话

ΣTD₀=**847.147 µs**。墙 **ExpandA+mul≈512µs（60.4%e2e · 父墙 88.1%）**。  
Sign/65 已知 ExpandA 死路禁盲复用；无新 ExpandA 手段 → **EXHAUST**（未 P3-S）。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| B00 | ΣTD₀=847.147；VERIFY PASS；父墙 ExpandA_matvec 68.5% |
| B01 | ExpandA+mul **88.1%** 父墙 · **60.4%e2e**；INTT+P2R 11.9%；**EXHAUST_expandA_known_dead_ends** |

下一：**Verify-44 B00**。87 仍排队。

---

## RG

`docs/specs/reasoning-graphs/rg-950-mldsa44-keygen-aiv-mi1.yaml`
