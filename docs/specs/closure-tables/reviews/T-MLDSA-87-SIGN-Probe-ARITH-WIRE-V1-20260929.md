# Stage-gate review — T-MLDSA-87-SIGN · Probe · arith-vec Wire V1

| 项 | 值 |
|----|-----|
| CT | `docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml` |
| stage | Probe（arith-vec W1–W3 / Wire V1） |
| subagent | `bc-314a3302-df42-5b9e-adc9-225136ebb278` |
| rounds | r1 **FAIL** → 整改 → r2 **PASS_WITH_NITS** |
| reviewed_at | 2026-09-29 |
| 升 Γ | **否**（retrospective） |

## Verdict: PASS_WITH_NITS

## 本波事实（证据）

| 项 | 结果 |
|----|------|
| W1 Reduce32/Caddq | ADOPT（SIM ≈27–28×） |
| W2 V2-B | REJECT（573324 vs 490279） |
| W2 V2-A hybrid | REJECT（642024 vs 490279）；And/Xor int32 blocked |
| KeyGen Wire V1 | tick **4406339**（≈−5.6%）ACVP PASS |
| Sign Wire V1 | tick **6637690**（≈−1.1%）ACVP sig 4627B PASS |
| RG | `rg_validate` + `rg_viz` 绿；viz `:8765/rg-mldsa87-sign-internal.viz.html` |
| cannbot | api-best-practices 已读；sync-audit `skipped_no_handshake_change` |

## r1 FAIL → 整改

1. `closure-tables/INDEX.md` 过期 Certify-prep → **Stop**
2. CT `M_probe` 误记已 `tests_ok` 的 `C-DSA-ARITH-VEC` → `[]`；`next=Stop`
3. `cannbot.status` → `skipped_no_handshake_change`
4. `ascendc-tests/INDEX.md` 补 V2-A；删误放 `params.h`；J-DSA 澄清 Caddq 未嵌

## r2 nits（已顺手处理）

1. `PENDING_CERT.md` 现行叙述刷到 Stop / `M_probe=∅`
2. 本文件落盘；CT `stage_review.verdict=PASS`

## Notes

功能证据与台账主链可验收；**勿催升 Γ**；可选 W4 Decompose 非 Missing。
