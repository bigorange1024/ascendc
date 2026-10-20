# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `d835cc30`+  
**机时**：**不用了**（xmss_auth lean 4/4 完 · 禁 keepalive）

## ★ 刚完成

`wots_xmss_auth_shard`：154×leaf0。N1=**64.6% Sign**；η@35≈18.9；  
整签稀释上界约 **−60%**（远大于仅 WotsSign 的 ~9%）。

## ★ 下一刀（冷）

incubating Sign：优先接 **XmssNode/auth 叶** chain 分片；归约用流同步，禁硬 SyncAll。
