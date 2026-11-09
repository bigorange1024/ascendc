# ML-DSA-65 Verify 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **S65VFY-B01 PASS（ExpandA 墙 54.7%）**

---

## 现在在做什么

**ΣTD₀=1734.140 µs**。B01：最大墙 **ExpandA_matvec≈948µs（54.7%）**；unpack+μ 26.1%。  
与 Sign/KG 同构 ExpandA 墙；已知 SHAKE-VF/Â-GM 死路禁盲复用。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| B00 | ΣTD₀=1734.140 |
| **B01** | ExpandA_matvec **54.7%** · unpack_μ 26.1% · rest 14.8% · chal 4.4% |

证据：`runs/s65vfy-b00-*`、`runs/s65vfy-b01-probe-*`。
