# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `1f341372`+  
**机时**：**要用**（Sign 内 HT auth 多 AIV 叶分片 · 禁 keepalive）

## ★ 刚完成

incubating shake-128f Sign：`XmssNode` 接 `WotsPkChainsFillBatch`（`SLH_WOTS_PK_BATCH`）。  
NPU N1K1：OFF **407218** → ON **346208** µs（**−15%** / 1.176×）。qa：`2026-10-20-FIPS205-Sign-XmssNode-WOTS_PK批.md`。

## ★ 进行中 / 下一刀

探针 auth 分片上界 ~65% Sign / η≈19 尚未进真签；本刀仅单 AIV ProcessInline。  
下一刀：Sign 内 HT auth 叶 **多 AIV 分片** + Host/两段 launch 归约（**禁硬 SyncAll**）。

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
