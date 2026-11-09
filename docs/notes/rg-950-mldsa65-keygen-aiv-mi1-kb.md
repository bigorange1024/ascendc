# ML-DSA-65 KeyGen 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **KeyGen-65 EXHAUST → 转 Verify-65**

---

## 终态一句话

ΣTD₀=**1427.638 µs**。墙 **ExpandA+mul≈933µs（65.4%e2e）**。  
Sign 已知 ExpandA 死路禁盲复用；无新 ExpandA 手段 → **EXHAUST**（未 P3-S）。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| B00 | ΣTD₀=1427.638；VERIFY PASS |
| B01 | ExpandA_matvec 72.3% |
| B02 | ExpandA+mul **90.6%** 父墙 · **65.4%e2e**；INTT+P2R 9.4% |

下一：**Verify-65 B00**。44/87 仍排队。
