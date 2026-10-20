# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `e5652b3c`+  
**机时**：**要用**（Sign HT auth 多 AIV · 禁 keepalive）

## ★ 已交付

Sign `XmssNode`←`WotsPkChainsFillBatch`：NPU **407218→346208 µs（−15%）**。  
NPU 默认 `SLH_WOTS_PK_BATCH=1`（corr 绿）。qa：`…Sign-XmssNode-WOTS_PK批.md`。

## ★ 下一刀（进行中）

多 AIV auth：契约 `slh_sign_auth_shard_design.hpp`。  
实现要点：kernel **加 workspace GM**（aux 160B 不够 35×32 chain 槽）+ Host 每层两段 launch；禁 SyncAll。  
垂直切片建议：先 Wots leaf0 两段 launch，再抬到 HT 7 叶/层。

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
