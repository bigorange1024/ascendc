# AGENT_HANDOFF

**日期**：2026-10-27  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（表 A / §4 / 表 B 已本地写回；勿再上机重测）

## ★ 现行真相

- 主口径 Host `T_io`；ΣTD 旁注。
- **已刷入库**：§3/§5/§6；表 C.0；**表 A** 72/72；**§4**（Cube KeyGen N20 †）；**表 B** 36/36 K1+K8（救援自 `pending_tio_20261026T083702Z_rescue`）。
- TSV：`qa/2026-10/tsv-slhdsa-batch-inst-tio-k1k8-20261026.tsv`。

## ★ 事故教训（已闭环）

长测只探活、不 checkpoint → 强关险丢表 B。本轮靠 persist 磁盘 + 救援 rsync 找回。下次长测：每完成一组 lean 就拉 `results.tsv`。

## ★ 下一刀（不耗卡时）

1. （可选文档）Cube KeyGen N20 CORR_FAIL† 根因 / 是否再上机  
2. 无强制上机任务
