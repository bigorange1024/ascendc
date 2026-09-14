# Ops12 SIM Report

- Generated: 2026-09-14T05:14:41Z
- Mode: `SIM_DIRECT=1 RUN_ROUNDS=2` — compile once / run N per case
- Fix: round≥2 keeps `golden_*` / `cross_backend.txt`
- Runbook: `graph-tests/OPS12-RUNBOOK.md` · matrix: `scripts/ops12_sim_matrix.sh`

| id | Alg | route | status | Total tick | rounds | wall_s |
|----|-----|-------|--------|------------|--------|--------|
| KG16 | 13 | cann | **PASS** | 1025870 | 2 | 402 |
| KK07 | 16 | cann | **PASS** | 1207487 | 2 | 477 |
| EN16 | 14 | cann | **PASS** | 1004665 | 2 | 392 |
| EP07 | 17 | cann | **PASS** | 1070051 | 2 | 415 |
| DN16 | 15 | cann | **PASS** | 624617 | 2 | 213 |
| DP07 | 18 | cann | **PASS** | 1746282 | 2 | 683 |
| AK-G | 13 | aiv | **PASS** | 1275937 | 2 | 491 |
| AK-K | 16 | aiv | **PASS** | 1358170 | 2 | 521 |
| AE-E | 14 | aiv | **PASS** | 1885240 | 2 | 640 |
| AE-P | 17 | aiv | **PASS** | 1977624 | 2 | 692 |
| AD-D | 15 | aiv | **PASS** | 456694 | 2 | 170 |
| AD-P | 18 | aiv | **PASS** | 2511398 | 2 | 876 |

PASS count: 12/12
