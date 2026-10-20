# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `ece5bd8c`+  
**机时**：**要用**（XMSS auth×WOTS 分片稀释 · 禁 keepalive）

## ★ 进行中

`wots_xmss_auth_shard`：128f 每 HT 层 auth = 1+2+4=**7** 颗满长 WOTS leaf；×d=22 → **154**×leaf0 分片。  
相对「仅 22×WotsSign 上界」这才是 HT 大头；估 %Sign / η。

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
