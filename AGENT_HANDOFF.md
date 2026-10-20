# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `aac22708`  
**机时**：**不用了**（256f + stable-192 WOTS_PK A/B 已齐）

## ★ 本轮

1. incubating Sign-**256f**：接线 kN=32/kLen=67 → N1K1 **−7.1%** · NPU 默认 ON  
2. stable SHAKE-**192\***：`kN` 16→24 + 接线 + batch_k tile=2 → Sign-192f **−4.2%** · NPU 默认 ON  
3. qa：`…Sign-256f与stable192-WOTS_PK批.md` · stamps `…T093453Z` / `…T093641Z`

## ★ 对照

| 树 | NPU WOTS_PK vs OFF |
|----|-------------------:|
| 128f | −11%～−15% |
| 192f（inc/stable） | ≈−4.2% |
| 256f（inc） | −7.1% |

## ★ 下一刀（可选）

- stable-256：放开 `kN=32` + 接线  
- auth shard → stable

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
