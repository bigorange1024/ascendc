# 2026-10-09 — E5a sign_dispatch（Sign 挂批预备）

关键字：**sign_dispatch** · tick **3770669** · 非完整 Sign · SIGN-VEC **仍 open**

## 结果

| 项 | 值 |
|----|-----|
| 探针 | `SLH_PROBE=sign_dispatch` · 128f |
| 调度 | `RunLeaf0Ub` → `RunForsLeavesUb` |
| CPU | **PASS**（wots pk + fors leaves） |
| SIM | **PASS** · Total tick **3770669** · wall≈818s |

对照：E3 3322365 + E4 430590 ≈ 3752955；差额≈双段 TPipe。

权威：`/opt/cursor/artifacts/e5-sign-dispatch-cpu.log` · `e5-sign-dispatch-sim.log`

## 边界

**不**关闭 `C-SLHDSA-SIGN-VEC-SIM`（需 device SignInternal + liboqs accept）。  
设计：[`docs/notes/F205-SLH-DSA-E5-Sign挂批设计.md`](../../docs/notes/F205-SLH-DSA-E5-Sign挂批设计.md)
