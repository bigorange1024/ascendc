# 950PR 单用例 MI=1 加速 · 大战序 INDEX

**刷新**：2026-11-09 · **DSA 65/44/87 全参数组×三算子均 EXHAUST**；KEM-768 P3-S；下一 **KEM 扩参**（512/1024）。

目标：e2e≥**10%** / brick≥**20%** · MI=1。

| 族 | 参数 | 算子 | 状态 | KB |
|----|------|------|------|-----|
| KEM | 768 | ×3 | **P3-S** | 各 kb |
| DSA | 65 | ×3 | **EXHAUST** | 各 kb |
| DSA | 44 | ×3 | **EXHAUST** | 各 `rg-950-mldsa44-*-kb.md` |
| DSA | 87 | ×3 | **EXHAUST** | 各 `rg-950-mldsa87-*-kb.md` |
| KEM | 512/1024 | ×3 | **排队短波** | — |

```text
KEM-768 P3-S → DSA-65/44/87 全 EXHAUST（ExpandA 或 44-Sign chal_z_hint）→ KEM-512/1024
```

## 关键对照
| 参数 | Sign 最大墙 | 备注 |
|------|-------------|------|
| 65 | ExpandA ~45–52% | VF/缓存死路 |
| 44 | **chal_z_hint 65%**（≠ExpandA） | pointwise VF 负收益 |
| 87 | ExpandA ~58% | 同 65 死路 |

## RG
- 大战序：`docs/specs/reasoning-graphs/rg-950-pqc-mi1-campaign.yaml`
- 各参数组×算子 yaml / kb 已积累
