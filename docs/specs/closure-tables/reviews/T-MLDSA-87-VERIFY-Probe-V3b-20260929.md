# T-MLDSA-87-VERIFY · Probe · V3b INTT-exit UseHint fuse · 2026-09-29

| 项 | 值 |
|----|-----|
| stage | Probe（V3b · 优化实验收束） |
| CT | `T-MLDSA-87-VERIFY.yaml` |
| reviewer | Methodology Reviewer · Task `bc-957408ee-2209-5e5c-a996-740f947e97aa` |
| verdict | **PASS**（2 minor 已回写：M_cert→`missing`；ExpandA/点积无新 tick 已标注结构/先例） |
| recommended_next | **Stop** |

## 实验结论

| 实验 | 判定 |
|------|------|
| Gather NTT/INTT（V3） | **ADOPT** · SIM tick **5156544** vs scalar **5477495**（Δ≈−5.86%） |
| ExpandA 单次预计算 | **REJECT** · 结构：不省 56×SHAKE（无本波独立 tick） |
| 点积向量 | **不重开** · 承 Sign V2-A/B（无本波独立 tick） |
| INTT 出口 Caddq+UseHint fuse（V3b） | **ADOPT** · SIM tick **5061929** vs V3 **5156544**（Δ≈−1.83%；vs scalar ≈−7.59%） |

## 证据

- CPU aiv accept/reject：`/opt/cursor/artifacts/verify-v3b-cpu-{accept,reject}.log`
- SIM aiv accept：`/opt/cursor/artifacts/verify-v3b-sim-accept.log`（tick 5061929）
- SIM aiv reject：`/opt/cursor/artifacts/verify-v3b-sim-reject.log`（tick 4981324）
- V3 基线：`/opt/cursor/artifacts/verify-aiv-sim-accept.log`（5156544）
- scalar 基线：`/opt/cursor/artifacts/verify-device-sim-accept.log`（5477495）
- 默认路径：`VERIFY_NTT=aiv` → `InttPreReduce32CaddqUseHint`；scalar 仍可 A/B
- 未跑：NPU（V4 另授）
