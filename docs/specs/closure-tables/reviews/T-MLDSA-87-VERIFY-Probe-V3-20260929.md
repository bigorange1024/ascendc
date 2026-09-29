# T-MLDSA-87-VERIFY · Probe · V3 单核优化实验 · 2026-09-29

| 项 | 值 |
|----|-----|
| stage | Probe（V3 Gather + ExpandA 评估） |
| CT | `T-MLDSA-87-VERIFY.yaml` |
| reviewer | Methodology Reviewer · Task `bc-2b89a131-8895-5c3c-9a8e-af4789880ef1` |
| verdict | **PASS**（2 minor 已回写） |
| recommended_next | **Stop** |

## 实验结论

| 实验 | 判定 |
|------|------|
| Gather NTT/INTT（`VERIFY_NTT=aiv`） | **ADOPT** · SIM tick **5156544** vs scalar **5477495**（Δ≈−5.86%） |
| ExpandA 单次预计算 | **REJECT** · 不省 56×SHAKE |
| 点积向量 | **不重开** |

## 证据

- CPU aiv accept/reject：`/opt/cursor/artifacts/verify-device-aiv-cpu-*.log`
- SIM aiv accept：`/opt/cursor/artifacts/verify-aiv-sim-accept.log`（tick 5156544）
- 默认路径：`VERIFY_NTT=aiv`；scalar 仍可 A/B
- 未跑：aiv SIM reject · NPU（V4）
