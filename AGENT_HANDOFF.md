# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `5e244bf8`  
**机时**：**要用**（抬 leaf shard → HT auth / 整签 · 禁 keepalive）

## ★ 已交付

1. Sign `XmssNode`←`WotsPkChainsFillBatch`：NPU **407218→346208 µs（−15%）**；NPU 默认批 ON  
2. **垂直切片** `SLH_WOTS_LEAF_SHARD`：Host 两段 launch（禁 SyncAll）；CPU/NPU **N=1/5/7** wots corr 全绿

## ★ 下一刀

把 leaf0 两段 launch 抬到 HT 每层 7 auth 叶 → 整签；契约见 `slh_sign_auth_shard_design.hpp`。

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
