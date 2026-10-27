# AGENT_HANDOFF

**日期**：2026-10-27  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**不用了**（Cube KeyGen N=20 CBD 复测 6/6 PASS 已写回 §4；勿空转占卡）

## ★ 现行真相

- 主口径 Host `T_io`；ΣTD 旁注。
- **已刷入库**：§3/§5/§6；表 C.0；**表 A** 72/72；**§4 36/36 PASS**（Cube KeyGen † 已清）；**表 B** 36/36。
- **Cube KeyGen MULTI_INST**：CBD 内嵌修 `dc53c8fa`；SIM 512/768/1024 绿；**NPU** stamp `cbd_kg_n20_20261027T030027Z` · N=1/20 ×3 **PASS**。纪要 [`qa/2026-10/2026-10-27-Cube-KeyGen-MULTI_INST-CBD内嵌修复.md`](qa/2026-10/2026-10-27-Cube-KeyGen-MULTI_INST-CBD内嵌修复.md)。

## ★ 事故教训（已闭环）

长测只探活、不 checkpoint → 强关险丢表 B。本轮靠 persist 磁盘 + 救援 rsync 找回。下次长测：每完成一组 lean 就拉 `results.tsv`。

## ★ 下一刀

无强制上机任务。新命题再开。
