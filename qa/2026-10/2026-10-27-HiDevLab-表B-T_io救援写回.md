# 2026-10-27 · HiDevLab 表 B T_io 救援写回

关键字：**表 B T_io** · `pending_tio_20261026T083702Z` · 救援 rsync · **36/36 PASS** · 卡时不用了

## 背景

- 2026-10-26 HiDevLab 链：表 A → KEM §4 → **表 B**；表 B 在远端跑完（`SLH_B_DONE` / `PENDING_CHAIN_DONE`）后机时被强关。
- 本轮只探活、未边跑边拉 → 一度以为表 B 丢失。用户重新 READY 后：先查 persist，有则拖，**不再重测**。

## 救援

| 项 | 结果 |
|----|------|
| 本机救援目录 | `/opt/cursor/artifacts/pending_tio_20261026T083702Z_rescue/` |
| lean 目录 | **36**（shake+sha2 × 6 参数 × KeyGen/Sign/Verify） |
| K1 / K8 RESULT | **36 + 36** unique PASS（与 lean TSV 去重后一致） |
| 远端再连 | READY 后再探 `100.66.15.100:2222` **超时**；本机副本已齐，**不重测** |

## 入库

| 产物 | 路径 |
|------|------|
| TSV | [`tsv-slhdsa-batch-inst-tio-k1k8-20261026.tsv`](tsv-slhdsa-batch-inst-tio-k1k8-20261026.tsv) |
| 主表 | `qa/pqc_operators_perf_910B3.md` §7/§8 **表 B** 主栏换 Host `T_io` |

吞吐比用连续式 `8·T_io(K=1)/T_io(K=8)`（Sign 整数 op/s 常为 0）。

## 读数摘要

- SHAKE-128\*：**1.04–1.33×**（跨槽批；Verify 最高）
- SHAKE 192/256：约 **0.9–1.1×**
- SHA2：约 **1.00–1.10×**（串行槽）

## 卡时

**不用了。** 表 A / §4 / 表 B 均已本地写回；遗留仅 Cube KeyGen N20 正确性（†），非本救援范围。
