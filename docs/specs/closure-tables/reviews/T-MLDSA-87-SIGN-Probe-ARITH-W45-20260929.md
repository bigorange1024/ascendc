# Stage-gate review — T-MLDSA-87-SIGN · Probe · arith-vec W4/W5

| 项 | 值 |
|----|-----|
| CT | `docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml` |
| stage | Probe（W4 Decompose/Hint/ChkNorm · W5 PackW1） |
| subagent | `bc-266e25e8-a51f-5746-8128-7c7079d656e7` |
| verdict | **PASS_WITH_NITS** |
| reviewed_at | 2026-09-29 |
| 升 Γ | **否** |

## SIM 判决（REPEATS=64）

| OP | scalar | vector | 判决 |
|----|--------|--------|------|
| decompose | 425898 | 30093 | ADOPT（未嵌） |
| makehint | 616268 | 430716 | ADOPT（未嵌） |
| chknorm | 516368 | 37879 | ADOPT（未嵌） |
| pack_w1 | 689736 | 366629 | ADOPT（未嵌） |

## Nits（已顺手改）

1. INDEX / PENDING_CERT 刷到 W4/W5 done  
2. 计划 §3 ARITH_OP 枚举 + capability title  

## Notes

微探针可验收；**勿**把 ADOPT 当成 Sign 已嵌入；不催 Γ。
