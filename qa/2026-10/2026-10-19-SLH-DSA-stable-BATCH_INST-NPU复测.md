# 2026-10-19 · SLH-DSA stable `BATCH_INST` NPU 复测

## 结论

**108/108 PASS**（corr + msprof lean）· CANNLab Ascend910B3 · `TREE=stable` · tip `c61ee788`

| 项 | 值 |
|----|-----|
| stamp | `slhdsa_batch_allparams_stable_20261019T030135Z` |
| 墙钟 | 2026-10-19T11:01:51+08 → 14:22:59+08（≈3h21） |
| 契约 | `MULTI_INST×BATCH_INST`；corr `1:1 1:8`；lean `1:1 1:8`（KG/Ver 另 `40:1`） |
| 指标 | ΣTD ← **msprof** `op_summary*.csv` Task Duration；禁 host wall |
| 原始 | 远端 `/mnt/workspace/user_data/slhdsa_batch_allparams_stable_20261019T030135Z` · 本地 [`artifacts/…030135Z`](/opt/cursor/artifacts/slhdsa_batch_allparams_stable_20261019T030135Z) |
| TSV | [`artifacts-slhdsa-batch-inst-stable-20261019-results.tsv`](artifacts-slhdsa-batch-inst-stable-20261019-results.tsv) · lean 点 [`…-lean-k1k8.tsv`](artifacts-slhdsa-batch-inst-stable-20261019-lean-k1k8.tsv) |

## 读数（与 2026-10-15 incubating 表 B 同口径）

- SHAKE-**128\***：吞吐比 K8/K1 ≈ **1.12–1.24×**（跨槽 Hash 批）
- SHAKE-192/256、SHA2：≈ **1.0×**（串行槽；ΣTD≈8×）
- 例：shake-128f Sign N1 K1 ΣTD=407213.700 µs；K8=2662594.400 µs（ops/s 2.456→3.005）

## 机时

测完 **不用了**（本链已采齐写回；禁 keepalive）。
