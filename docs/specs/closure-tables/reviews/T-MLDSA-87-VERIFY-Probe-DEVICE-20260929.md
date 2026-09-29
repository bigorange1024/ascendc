# T-MLDSA-87-VERIFY · Probe · Device Verify_internal scalar · 2026-09-29

| 项 | 值 |
|----|-----|
| stage | Probe（Device 1-launch · VERIFY_NTT=scalar） |
| CT | `T-MLDSA-87-VERIFY.yaml` |
| reviewer | Methodology Reviewer · Task `bc-4a5cc016-f048-58ed-affa-ca09e61e6fcb` |
| verdict | **PASS**（2 minor 文档） |
| CPU | accept tc169 + reject tc166 PASS |
| SIM | accept tc169 · Total tick **5477495** |
| recommended_next | **Stop**（V3 aiv 可选另授） |

## 判决

- 允许 `C-DSA87-VERIFY-INTERNAL.tests_ok=true`（V2=scalar Device；aiv=V3）  
- 不升 Γ / incubating/stable  
- minor：INDEX SIM 列、边界笔记焦点 — 主 Agent 已回写  

## 证据

- `/opt/cursor/artifacts/verify-device-cpu-accept-recheck.log`  
- `/opt/cursor/artifacts/verify-device-cpu-reject-recheck.log`  
- `/opt/cursor/artifacts/verify-device-sim-accept.log`（或 terminal SIM 段）
