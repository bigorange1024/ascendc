# Cube MI=1 加速 · 战役知识库

**刷新**：2026-11-10 · **KEM-768×3 P3-S**（双 AIV SampleNTT）

---

## 现在在做什么

Cube KEM-768 Encaps/Decaps/KeyGen 均 **P3-S** · ΣTD。与多核 ops/s **分表**。  
生产默认 **KEEP 双 AIV SampleNTT**。下一：扩参短波（512/1024）或 DSA-cube 剖面。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| **C-E768-B00** | ΣTD₀=**420.446 µs** |
| **C-E768-B01/B02** | Phase0 / **SampleNTT** 墙 |
| **C-E768-H01** | 按行 batch **FAIL_NO_GAIN** |
| **C-E768-H02** | 双 AIV：e2e **+22.6%**（420→325）phase0 **+36.6%** → **P3-S KEEP_DUAL** |
| **C-D768-B00** | ΣTD₀=**711.103 µs** |
| **C-D768-H01** | 双 AIV：e2e **+12.5%**（711→622） → **P3-S KEEP_DUAL** |
| **C-K768-B00** | ΣTD₀=**435.732 µs** |
| **C-K768-H01** | 双 AIV（9-poly 0..4/5..8）：e2e **+21.5%**（436→342） → **P3-S KEEP_DUAL** |

证据：`docs/notes/evidence-950-cube-mc/`。

**关键**：FO/G 后 SyncAll + 双 AIV 分行 SampleNTT；禁单 AIV SHAKE batch；禁盲挂 aiv R_U。
