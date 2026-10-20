# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip 将进 `WotsPkChainsFill` 切面 + NPU 默认批  
**机时**：**要用**（Sign HT auth 多 AIV · 禁 keepalive）

## ★ 已交付（本轮）

- `XmssNode` ← `WotsPkChainsFillBatch`；NPU Sign **407218→346208 µs（−15%）**
- NPU `run.sh` 默认 `SLH_WOTS_PK_BATCH=1`；lean 须 `SLH_MODE=sign`
- qa：`2026-10-20-FIPS205-Sign-XmssNode-WOTS_PK批.md`
- 多 AIV 设计契约：`slh_sign_auth_shard_design.hpp`；`WotsPkChainsFill` 已抽出

## ★ 进行中

按契约实现 Host 每层 SHARD→sync→REDUCE；接真 `iLeaf`/ADRS；整签 lean vs 346208。  
禁硬 SyncAll（507015）。

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
