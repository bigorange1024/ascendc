# Decaps-768 单 AIV 加速 · 实验列表

| 项 | 内容 |
|----|------|
| **例子** | **ML-KEM-768 · aiv-ntt · Decaps · MI=1 · 单 AIV** |
| **路径** | `ascend950-tests/probe-stable-ops-950/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k3` |
| **目标** | e2e ΣTD ≥ **10%**；关键砖块 ≥ **20%**（相对本载体 ΣTD₀） |
| **ΣTD₀** | **1075.347 µs**（D-B00） |
| **前序** | Encaps-768 P3-S（R-u Barrett VF） |
| **其后** | KeyGen-768 →（KEM 三算子退出后）ML-DSA |
| **KB** | [`rg-950-decaps-768-aiv-mi1-kb.md`](rg-950-decaps-768-aiv-mi1-kb.md) |
| **过程** | 同 Encaps：[`rg-950-regtensor-single-op-实验过程设计.md`](rg-950-regtensor-single-op-实验过程设计.md)；禁提前 P3-X |

## 路线

B（剖面+最小改）→ R（VF，优先复用 Encaps Barrett basemul）→ H（壳）· 按刀反馈剪枝。

## 刀序（导演可剪）

| ID | 意图 | 成功 → | 失败 → |
|----|------|--------|--------|
| D-B00 | 锁 ΣTD₀ | D-B01 | BLOCKED |
| D-B01 | 切开选墙 + 最小改或书面须 VF | e2e≥10%→P3-S / R / H | D-B01b |
| D-R-u | 移植/对齐 Barrett basemul VF | P3-S / 下一墙 | 收紧或 H |
| D-H* | 壳 | P3-S | 切回 B/R |
| P3-S/X | 收官 | 停 · 开 KeyGen | — |
