# T-MLDSA-87-VERIFY · Probe · V3c SIM 全矩阵 · 2026-09-29

| 项 | 值 |
|----|-----|
| stage | Probe（V3c · 单核优化 SIM 全矩阵收束） |
| CT | `T-MLDSA-87-VERIFY.yaml` |
| reviewer | Methodology Reviewer · Task `bc-eba42b6e-496d-5021-a557-a289a409ef89` |
| verdict | **PASS**（2 minor 已回写） |
| recommended_next | **Stop** |

## 综合最优

`VERIFY_NTT=aiv` · `VERIFY_EXP=baseline`  
≡ Gather NTT/INTT + `InttPreReduce32CaddqUseHint` + ExpandA on-the-fly + 标量点积/ChkNorm/PackW1  
SIM accept tick **5061929**

## SIM 矩阵判决（相对 E2）

| ID | tick | 判决 |
|----|------|------|
| E0 scalar | 5477495 | 基线 |
| E1 Gather | 5156544 | ADOPT→被 E2 取代 |
| E2 fuse | **5061929** | **默认** |
| E3 pw_v2b | 5527864 | REJECT |
| E4 pw_v2a | 5937990 | REJECT |
| E5 pack_w1 | 5183805 | REJECT |
| E6 chknorm | 5116388 | REJECT |
| E7 expanda_pre | 6109336 | REJECT |
| E8 combo | =E2 | 无新 ADOPT |

## 证据

- 矩阵：`docs/notes/F204-ML-DSA-87-Verify_internal-单核优化SIM矩阵.md`
- 汇总：`/opt/cursor/artifacts/verify-sim-matrix-results.txt`
- E3–E7：`/opt/cursor/artifacts/verify-e-*-{cpu,sim}.log`
- E2：`verify-v3b-sim-{accept,reject}.log`
- E8 CPU：`verify-e8-baseline-cpu-{accept,reject}.log`
- 未跑：NPU（V4 另授）
