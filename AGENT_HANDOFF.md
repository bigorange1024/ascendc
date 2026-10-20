# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `48417180`+  
**机时**：**要用**（stable Sign · WOTS_PK_BATCH A/B 补测 → 再定默认）

## ★ 已交付

1. Sign `WOTS_PK_BATCH`：407218→346208 µs（−15%）  
2. XMSS auth 7 叶垂直切片 η@35≈22.6  
3. **Sign Host `SLH_SIGN_AUTH_SHARD`**：整签 N35 **84407** µs（vs 实测 ON 351929：**−76%**；vs OFF 407218：**−79%**）  
4. qa：`…Sign-Host-auth-22层分片.md` · stamp `sign_auth_shard_npu_20261020T081648Z`

## ★ 可选下一刀（非阻塞）

- 摊 FORS / 22×WotsSign / 合并 Host launch 降税（当前剩余 ~84 ms）  
- 满核 `MULTI_INST×BATCH_INST` 与 auth shard 组合

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
