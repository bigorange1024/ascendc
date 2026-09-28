# T-MLDSA-87-SIGN · Probe · C-DSA87-SIGN-INTERNAL Device S4+ Gather-INTT · 2026-09-28

## Verdict: PASS（S4+）

Gather 正向 + Gather-INTT（末层融 f=41978）嵌合 Sign_internal；ACVP tg12 tc166 CPU+SIM 绿。  
点积仍标量。

## Evidence

| 项 | 值 |
|----|-----|
| 探针 | `ascendc-tests/probe-f204-aiv-ntt-sign-device/` |
| `SIGN_NTT` | `aiv`（默认） |
| CPU | PASS · sig 4627B match · wall ≈38s |
| SIM | PASS · Total tick **6710050** · wall ≈1154s |
| vs S4 fwd-only | 7446383 → 6710050（≈−9.9%） |
| vs S3 scalar | 7717167 → 6710050（≈−13.0%） |
| INTT 原语 | `C-DSA-AIV-INTT` / `probe-f204-aiv-ntt-intt-gather`（A/B ≈4.61×） |

## Recommended next

**Certify-prep**（不升 Γ；retrospective）。点积向量化若要做，另开 Missing/探针。
