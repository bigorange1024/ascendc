# closure-tables/reviews — 阶段门禁评估记录

Skill：`.cursor/skills/formal-method/references/stage-gate-review.md`

| 记录 | 阶段 | 结论 |
|------|------|------|
| [`T-MLDSA-87-KEYGEN-Probe-20260925.md`](T-MLDSA-87-KEYGEN-Probe-20260925.md) | Probe（C-DSA-MOD-Q Host） | PASS |
| [`T-MLDSA-87-KEYGEN-Probe-SAMPLE-20260925.md`](T-MLDSA-87-KEYGEN-Probe-SAMPLE-20260925.md) | Probe（C-DSA-SAMPLE-KEYGEN Host ExpandS · aiv-ntt） | PASS |
| [`T-MLDSA-87-KEYGEN-Probe-PACK-KEYGEN-20260925.md`](T-MLDSA-87-KEYGEN-Probe-PACK-KEYGEN-20260925.md) | Probe（PACK + Host KEYGEN ACVP · aiv-ntt） | PASS |
| [`T-MLDSA-87-SIGN-Probe-ROUNDING-20260928.md`](T-MLDSA-87-SIGN-Probe-ROUNDING-20260928.md) | Probe（C-DSA-ROUNDING Host · Sign autopilot） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-87-SIGN-Probe-PACK-SIG-20260928.md`](T-MLDSA-87-SIGN-Probe-PACK-SIG-20260928.md) | Probe（C-DSA-PACK-SIG Host · Sign autopilot） | r1 FAIL（INDEX/CT）→整改中 |

命名：`<T-id>-<stage>-<YYYYMMDD>.md`（同日多轮加 `-r2`）。
