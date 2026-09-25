# Stage-gate review — T-MLDSA-87-KEYGEN · Probe（SAMPLE · aiv-ntt）

- **stage**: Probe（队首 `C-DSA-SAMPLE-KEYGEN` Host ExpandS）
- **CT**: `docs/specs/closure-tables/T-MLDSA-87-KEYGEN.yaml`
- **reviewed_at**: 2026-09-25
- **subagent**: Task `generalPurpose` · id `bc-311f2df7-f641-598f-992e-a7c0319e7bfc`
- **verdict**: **PASS**（第 1 轮 FAIL：`docs/notes/INDEX.md` 漏记；已补后复评 PASS）
- **rounds**: 2

## Verdict summary

| 维 | 结果 |
|----|------|
| G1 门禁 | PASS |
| G2 台账 | PASS（INDEX 补记后；`cg_validate` errs=0） |
| G3 落点 | PASS |
| G4 证据 | PASS（`probe-f204-aiv-ntt-sample-keygen/run.sh` ALL PASS） |
| G5 诚实 | PASS（Host only；route=aiv-ntt 命名；未升 Γ） |
| G6 下一步 | PASS（`Probe` → `C-DSA-PACK-KEY`） |

## Notes

本阶段可请用户做 **Probe 阶段验收**（≠ `确认 certified`）。  
下一刀：`C-DSA-PACK-KEY`。升 Γ 仍 retrospective 收工再追溯。
