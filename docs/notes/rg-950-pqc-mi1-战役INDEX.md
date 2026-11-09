# 950PR 单用例 MI=1 加速 · 大战序 INDEX

**刷新**：2026-11-09 · DSA-65 全 EXHAUST；**Sign-44 B00 ΣTD₀=3278.3**；87 排队。

目标：e2e≥**10%** / brick≥**20%** · MI=1。

| 族 | 参数 | 算子 | 状态 | KB |
|----|------|------|------|-----|
| KEM | 768 | ×3 | **P3-S** | 各 kb |
| DSA | 65 | Sign/KG/VFY | **EXHAUST**（ExpandA 墙） | 各 `rg-950-mldsa65-*-kb.md` |
| **DSA** | **44** | **Sign** | **B00→B01** | `rg-950-mldsa44-sign-aiv-mi1-kb.md` |
| DSA | 44 | KG/VFY | 排队 | — |
| DSA | **87** | 全算子 | 排队（44 后） | — |

```text
KEM-768 DONE → DSA-65 EXHAUST → Sign-44 → KG-44 → VFY-44 → 87 → KEM 扩参
```

## RG
- 大战序：`docs/specs/reasoning-graphs/rg-950-pqc-mi1-campaign.yaml`
