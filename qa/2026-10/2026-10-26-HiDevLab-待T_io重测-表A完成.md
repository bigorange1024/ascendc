# 2026-10-26 · HiDevLab 待 T_io 重测 · 表 A 完成

关键字：**HiDevLab** · **表 A T_io** · `pending_tio_20261026T083702Z` · 36+36 PASS

## 环境

- READY：`hidevlab-npu` / `100.66.15.100` · `ASCEND_DEVICE_ID=0` · Ascend910B3
- tip 脚本 + `gen_data` REPO `parents[5]` 修复（`c1a064d4`）

## 结果

| 矩阵 | 结果 | TSV |
|------|------|-----|
| SLH 表 A shake | **36/36 PASS** | [`tsv-slhdsa-shake-aiv-fullchip-tio-20261026.tsv`](tsv-slhdsa-shake-aiv-fullchip-tio-20261026.tsv) |
| SLH 表 A sha2 | **36/36 PASS** | [`tsv-slhdsa-sha2-aiv-fullchip-tio-20261026.tsv`](tsv-slhdsa-sha2-aiv-fullchip-tio-20261026.tsv) |

已刷入 `qa/pqc_operators_perf.md` §7/§8 表 A 主栏。

## 进行中

- KEM §4：AIV 满核 T_io OK；**cube N=20 正确性 FAIL**（仅 inst0 对齐，T_io 有打印但未入 PASS 行）——待查 MULTI_INST GM
- 表 B：排队在 KEM 链后

