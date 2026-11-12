# HiDevLab 950PR · Cube Sign/Verify · device ExpandA 重测

**日期**：2026-11-11  
**入口**：`scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh` · lean mode `dsa-cube-sv`  
**stamp**：`20261111T111507Z`（lean）· reject 波 `20261111T080026Z`  
**计划**：[`docs/notes/F204-ML-DSA-cube-ExpandA-950PR重测计划.md`](../../docs/notes/F204-ML-DSA-cube-ExpandA-950PR重测计划.md)

## 正确性

| 项 | 结果 |
|----|------|
| Verify reject × {44,65,87} N=1 | **3/3 PASS** |
| lean Sign+Verify × MI=1 + N=28 | **12/12 PASS** |

## 性能（ΣTD µs）

见 [`PERF-950PR-probe-stable-ops-lean.md`](../../ascend950-tests/PERF-950PR-probe-stable-ops-lean.md) §3/§4。  
vs 旧 Host-Â：MI=1 约 **+16%～+92%**；满核改为 **N=28**（真 AIC）。相对 AIV：Cube SV 全面更慢。

## 备注

- Host `kMaxMultiInst` / `MULTI_INST_MAX`：20 → **28**（Sign/Verify cube）。
- 勿与批处理 `ops/s` 混表；KeyGen / AIV 本波未重测。
