# Cube MI=1 加速 · 战役知识库

**刷新**：2026-11-10 · KEM-768 cube Encaps/Decaps/KeyGen **B00 齐**

---

## 现在在做什么

Cube KEM-768 · MI=1 · ΣTD。与多核 ops/s **分表**。  
Encaps：SampleNTT 墙；H01 batch FAIL → KEEP serial；下一刀候选双 AIV SampleNTT。  
Decaps/KeyGen：B00 已锁 → 各开 B01 细切。禁盲挂 aiv R_U。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| **C-E768-B00** | ΣTD₀=**420.446 µs** |
| **C-E768-B01** | Phase0 **~61.7%** → phase0_hash_prep_wall |
| **C-E768-B02** | FO 61.1 / **SampleNTT 142.6** / CBD 56.3 → phase0_samplentt_wall |
| **C-E768-H01** | 按行 batch **FAIL_NO_GAIN（−0.73%）**；KEEP serial |
| **C-D768-B00** | ΣTD₀=**711.103 µs**；VERIFY PASS |
| **C-K768-B00** | ΣTD₀=**435.732 µs**；VERIFY PASS |

证据：`docs/notes/evidence-950-cube-mc/` · 远端 `runs/c-*-20261110T/`。

**关键**：cube 墙 ≠ aiv；单 AIV SHAKE batch 未省墙。
