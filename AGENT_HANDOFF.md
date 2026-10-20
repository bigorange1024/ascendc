# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip（本轮 192f WOTS_PK 后）  
**机时**：**不用了**（Sign-192f WOTS_PK A/B 已齐）

## ★ 本轮

1. incubating Sign-**192f**：`kN=24` 已在；接线 `XmssNode`←`WotsPkChainsFillBatch`（kLen=51）  
2. NPU N1K1：**675594→647055 µs（−4.2%）** · corr 双绿 · stamp `…T092651Z`  
3. **NPU 默认 ON**（CPU/SIM 仍 OFF）；stable-192 **未**改（仍 kN=16）  
4. qa：`…Sign-192f-WOTS_PK批.md`

## ★ 对照

| 树 | NPU WOTS_PK vs OFF |
|----|-------------------:|
| incubating/stable 128f | −11%～−15% |
| incubating 192f | **−4.2%** |

## ★ 下一刀（可选）

- incubating Sign-256f 同刀（kN=32）  
- stable-192/256：先放开 `kN` 再接线  
- auth shard → stable

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
