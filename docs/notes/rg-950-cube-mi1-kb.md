# Cube MI=1 加速 · 战役知识库

**刷新**：2026-11-10 · **C-E768-H01 FAIL_NO_GAIN**（SampleNTT 按行 batch）

---

## 现在在做什么

Cube Encaps-768 · MI=1 · ΣTD。与多核 ops/s **分表**。  
默认 **保持串行 SampleNTT**（`C_E768_H_SAMPLE_NTT_BATCH=0`）。下一刀候选：双 AIV 切 SampleNTT 行 / 新哈希手段 / 书面多杠杆；**禁盲挂 aiv R_U**。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| **C-E768-B00** | ΣTD₀=**420.446 µs**；VERIFY PASS |
| **C-E768-B01** | Phase0 **259.6µs（~61.7%）**；matvec 61.4；tail 58.2；NTT_y 30.3；INTT_u 11.2 → **phase0_hash_prep_wall** |
| **C-E768-B02** | FO **61.1** / **SampleNTT 142.6（~54.8% phase0）** / CBD 56.3 → **phase0_samplentt_wall** |
| **C-E768-H01** | SampleNTT 按行 batch=k：VERIFY PASS；e2e 420.5→**423.6（−0.73%）**；SampleNTT 段 ≈142.6→153.0（−7.3%）→ **FAIL_NO_GAIN**；**KEEP serial** |

证据：`runs/c-e768-b00/b01/b02/h01-20261110T/`。

**关键**：cube 墙 ≠ aiv；单 AIV 内 SHAKE batch 未省墙（ProcessInline 仍串行置换）。
