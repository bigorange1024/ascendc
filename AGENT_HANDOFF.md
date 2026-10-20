# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `7b64b1da`  
**机时**：**不用了**（stable-256 WOTS_PK A/B 已齐）

## ★ 本轮

1. stable SHAKE-**256\***：`kN` 16→32 + 接线 → Sign-256f N1K1 **−7.1%** · NPU 默认 ON  
2. stamp `stable_sign_256f_wots_pk_batch_npu_20261020T095025Z` · tip `2757b279`  
3. qa 续写：`…Sign-256f与stable192-WOTS_PK批.md`

## ★ 对照（全系列）

| 树 | NPU WOTS_PK vs OFF |
|----|-------------------:|
| 128f | −11%～−15% |
| 192f | ≈−4.2% |
| 256f | ≈−7.1% |

## ★ 下一刀（可选）

- auth shard → stable  
- A+B（WOTS_PK + auth shard）

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
