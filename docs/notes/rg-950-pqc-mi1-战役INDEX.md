# 950PR 单用例 MI=1 加速 · 大战序 INDEX

**刷新**：2026-11-09 · Encaps-512 **P3-S +25.9%**（Barrett VF）；下一 **Decaps-512**。

目标：e2e≥**10%** / brick≥**20%** · MI=1。

| 族 | 参数 | 算子 | 状态 | KB |
|----|------|------|------|-----|
| KEM | 768 | ×3 | **P3-S** | 各 kb |
| DSA | 65/44/87 | ×3 | **EXHAUST** | 各 kb |
| **KEM** | **512** | **Encaps** | **P3-S (+25.9%)** | `rg-950-kem512-encaps-aiv-mi1-kb.md` |
| KEM | 512 | Decaps/KG | **下一 Decaps-B00** | — |
| KEM | 1024 | ×3 | 排队 | — |

```text
KEM-768 P3-S → DSA全参 EXHAUST → Encaps-512 P3-S → Decaps/KG-512 → Encaps-1024…
```
