# Cube MI=1 加速 · 战役知识库

**刷新**：2026-11-10 · **KEM-768×3 P3-S** · **Encaps-512 P3-S**

---

## 现在在做什么

Cube · MI=1 · ΣTD。768 三算子与 Encaps-512 均 **P3-S**（双 AIV SampleNTT）。  
下一：Decaps/KeyGen-512 同构短波 → 1024 → 或 DSA-cube。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| **C-E768-H02** | e2e **+22.6%** → **P3-S KEEP_DUAL** |
| **C-D768-H01** | e2e **+12.5%** → **P3-S KEEP_DUAL** |
| **C-K768-H01** | e2e **+21.5%** → **P3-S KEEP_DUAL** |
| **C-E512-B00** | ΣTD₀=**272.764 µs** |
| **C-E512-H01** | 双 AIV：e2e **+11.5%**（273→242） → **P3-S KEEP_DUAL** |

证据：`docs/notes/evidence-950-cube-mc/`。

**关键**：FO/G 后 SyncAll + 双 AIV 分行 SampleNTT 可跨参数组复用。
