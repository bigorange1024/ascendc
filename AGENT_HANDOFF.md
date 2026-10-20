# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `7cfab87d`+  
**机时**：**要用**（Sign Host 串 22 层 auth 分片 · 禁 keepalive）

## ★ 已交付

1. Sign `WOTS_PK_BATCH`：**407218→346208 µs（−15%）**  
2. leaf0 两段 launch；**XMSS auth 7 叶** η@35≈**22.6**（N1=14985 → N35=664 µs）  
3. qa：`…Sign-XMSS-auth-7叶分片.md` · stamp `…T075227Z`

## ★ 下一刀

Sign Host：FORS 后对 `layer=0..21` 跑 auth 7 叶 SHARD→sync→REDUCE + WotsSign/PkFromSig；整签 lean vs 346208。

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
