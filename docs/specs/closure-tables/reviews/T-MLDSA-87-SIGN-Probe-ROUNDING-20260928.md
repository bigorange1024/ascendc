# T-MLDSA-87-SIGN · Probe · C-DSA-ROUNDING · 2026-09-28

**Reviewer**：独立 Task subagent（r1 FAIL → 主控整改 → r2）  
**CT**：`docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml`

## r1（FAIL）

- 跑测已绿，但 `tests_ok`/CT/`INDEX`/`STATUS`/`PENDING` 未回写（G2 blockers）。

## 主控整改

- `graph.yaml`：`C-DSA-ROUNDING.tests_ok=true` + evidence
- CT：`missing_probe` 去 ROUNDING；`minimal_fill_head=C-DSA-PACK-SIG`
- INDEX：shared / ascendc-tests / closure-tables
- `PENDING_CERT`：ROUNDING=true
- `STATUS.md`：host=PASS

## r2（PASS）

- Reviewer Task 复跑 `run.sh` ALL PASS；G1–G8 闭环。
- minor：PENDING 文案曾残留旧 head（已改）。
- `recommended_next`: **C-DSA-PACK-SIG**
