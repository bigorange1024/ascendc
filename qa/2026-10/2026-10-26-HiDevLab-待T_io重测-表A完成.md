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

已刷入 `qa/pqc_operators_perf_910B3.md` §7/§8 表 A 主栏。

## 后续（已闭环）

- KEM §4：已刷；**cube N=20 正确性 FAIL†** 仍为债
- 表 B：远端跑完后强关；2026-10-27 从本机救援目录写回 —— 见 [`2026-10-27-HiDevLab-表B-T_io救援写回.md`](2026-10-27-HiDevLab-表B-T_io救援写回.md)

