# 950PR 单用例 MI=1 加速 · 大战序 INDEX

**刷新**：2026-11-09 · Sign+KG-65 EXHAUST；**Verify-65 B00 锁 ΣTD₀=1734.1**；用户锁定 44/65/87。

目标：e2e≥**10%** / brick≥**20%** · MI=1。

| 族 | 参数 | 算子 | 状态 | KB |
|----|------|------|------|-----|
| KEM | 768 | ×3 | **P3-S** | 各 kb |
| DSA | 65 | Sign | **EXHAUST** | `rg-950-mldsa65-sign-aiv-mi1-kb.md` |
| DSA | 65 | KeyGen | **EXHAUST** | `rg-950-mldsa65-keygen-aiv-mi1-kb.md` |
| **DSA** | **65** | **Verify** | **B00→B01** | `rg-950-mldsa65-verify-aiv-mi1-kb.md` |
| DSA | **44** | 全算子 | 排队（65 Verify 退出后） | — |
| DSA | **87** | 全算子 | 排队 | — |

## RG
- 大战序：`docs/specs/reasoning-graphs/rg-950-pqc-mi1-campaign.yaml`
- Sign-65：`docs/specs/reasoning-graphs/rg-950-mldsa65-sign-aiv-mi1.yaml`
