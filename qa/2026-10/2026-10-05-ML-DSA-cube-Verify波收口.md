# 2026-10-05 — ML-DSA cube Verify 波收口

关键字：**C-DSA{44,65,87}-VERIFY-CUBE** · `ver_fused_1` · CPU+SIM ACVP accept+reject · CT Stop · SIM tick 对照 · 图谱 tests_ok · 国庆 NPU 下电

## 结论

- Verify cube 波 44→65→87 全绿；CT `T-MLDSA-CUBE-VERIFY-WAVE` → `next=Stop` · `missing=[]`
- Methodology Reviewer **PASS**（2026-10-05）：`docs/specs/closure-tables/reviews/T-MLDSA-CUBE-VERIFY-WAVE-Probe-2026-10-05.md`
- 图谱入库 `tests_ok=true`（candidate；Γ retrospective 不催升）
- 单用例 SIM：65/87 cube 优于 aiv（约 −16% / −30%）；44 打平；详见 `docs/notes/F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md`
- 真机对照待 ≥2026-10-08（远程下电）

## 证据

- `ascendc-tests/probe-f204-cube-verify-device-{44,65,87}/STATUS.md`
- `/opt/cursor/artifacts/cube-verify-*-{cpu,sim}-{accept,reject}.log`
