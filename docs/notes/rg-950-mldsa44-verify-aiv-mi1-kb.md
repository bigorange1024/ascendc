# ML-DSA-44 Verify 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **Verify-44 EXHAUST → 转 DSA-87**

---

## 终态一句话

ΣTD₀=**1046.425 µs**。墙 **ExpandA≈466µs（44.5%e2e · 父墙 89.5%）**。  
继承 ExpandA 死路禁区 → **EXHAUST**（未 P3-S）。DSA-44 三算子均退出。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| B00 | ΣTD₀=1046.425；ExpandA_matvec 49.7% |
| B01 | ExpandA-only **89.5%** 父 · **44.5%e2e**；mul 10.5%；**EXHAUST_expandA_known_dead_ends** |

下一：**S87-B00**（Sign-87）。

---

## RG

`docs/specs/reasoning-graphs/rg-950-mldsa44-verify-aiv-mi1.yaml`
