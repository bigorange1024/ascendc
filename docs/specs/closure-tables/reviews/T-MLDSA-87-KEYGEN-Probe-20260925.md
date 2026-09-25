# Stage-gate review — T-MLDSA-87-KEYGEN · Probe

- **stage**: Probe（队首 `C-DSA-MOD-Q` Host）
- **CT**: `docs/specs/closure-tables/T-MLDSA-87-KEYGEN.yaml`
- **reviewed_at**: 2026-09-25
- **subagent**: Task `generalPurpose` · id `bc-7270918a-fd19-50e6-9389-64d166b50ba3`
- **verdict**: **PASS**（G5 一条 minor：statement 曾偏「设备」；主 Agent 已收紧表述）
- **rounds**: 1

## Verdict summary

| 维 | 结果 |
|----|------|
| G1 门禁 | PASS |
| G2 台账 | PASS（`cg_validate` errs=0） |
| G3 落点 | PASS |
| G4 证据 | PASS（`probe-f204-mod-q-host/run.sh` ALL PASS） |
| G5 诚实 | minor → 已改 `C-DSA-MOD-Q.statement` |
| G6 下一步 | PASS（Certify / PARAM-CARD） |

## Notes

本阶段可请用户做 **Probe 阶段验收**（≠ `确认 certified`）。  
升 Γ 仍用：`确认 certified: C-DSA87-PARAM-CARD` 或加 `,C-DSA-MOD-Q`。
