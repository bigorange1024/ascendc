# Cube MI=1 加速 · 战役知识库

**刷新**：2026-11-10 · **C-E768-B01 PASS**（Phase0 主墙）

---

## 现在在做什么

Cube Encaps-768 · MI=1 · ΣTD。与多核 ops/s **分表**。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| **C-E768-B00** | ΣTD₀=**420.446 µs**；VERIFY PASS |
| **C-E768-B01** | 探针 CUT：Phase0(FO+Prep) **259.6µs（~61.7%）**；matvec+dot 61.4；tail INTT_v/pack 58.2；NTT_y 30.3；INTT_u 11.2。书面：**phase0_hash_prep_wall** → 下一刀 **非盲挂 aiv R_U**；优先 H/哈希·Prep 或书面 need 新手段 |

证据：`runs/c-e768-b00-20261110T/` · `runs/c-e768-b01-20261110T/`。

**关键**：cube 墙序 **≠** aiv（aiv 主墙 basemul）。禁 blind-port-aiv-R_U。
