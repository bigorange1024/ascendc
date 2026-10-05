# F204 · ML-DSA cube-ntt vs aiv-ntt · 单用例 SIM Total tick 对照

**日期**：2026-10-05  
**口径**：同参数组 · 同 ACVP 向量族 · **1 用例 1 launch** · CAModel Total tick  
**禁**：把 SIM tick 冒充 NPU µs；把 CPU twin wall 当吞吐结论。

## 总表（accept / KeyGen·Sign 为单向量）

| 算子 | 44 aiv → cube | 65 aiv → cube | 87 aiv → cube |
|------|---------------|---------------|---------------|
| KeyGen | 1 577 075 → **1 929 816**（+22%） | 2 761 251 → **3 045 077**（+10%） | 4 406 339 → **4 796 382**（+9%） |
| Sign | 6 732 003 → **7 468 511**（+11%） | 4 465 110 → **4 187 034**（**−6%**） | 6 550 017 → **5 013 436**（**−23%**） |
| Verify accept | 2 102 017 → **2 106 910**（≈0%） | 3 433 926 → **2 897 088**（**−16%**） | 5 061 929 → **3 548 417**（**−30%**） |
| Verify reject | 2 320 635 → **2 329 598**（≈0%） | 3 123 639 → **2 530 317**（**−19%**） | 4 981 324 → **3 488 891**（**−30%**） |

证据：各 `probe-f204-{aiv-ntt,cube}-*-device-*/STATUS.md`；Verify cube 日志 `/opt/cursor/artifacts/cube-verify-{44,65,87}-sim-*.log`。

## 读数

1. **驻留模型**：cube 战役钉死 **1 MIX = 1 用例**（不共享 AIC）。本表**不含**多用例摊 Cube 的收益。
2. **维数越大越赚**：Verify/Sign 在 65/87 上 cube 明显更低；44 Verify 打平，KeyGen/Sign-44 倒挂——pad16 + MIX SyncAll 固定开销相对更贵。
3. **KeyGen 全程 cube 略亏**：墙少、业务轻，壳开销盖过吞吐。
4. **路线选择**：若目标是单核 SIM tick / 大参数组 Verify·Sign，cube 有优势；小参数组 KeyGen 或强制 aiv 生态对齐时不必强换。

## 与 NPU

国庆远程真机下电；**NPU 对照待 ≥2026-10-08**。届时应用同一 ACVP 向量抽 `task_duration` / profiling，禁止直接外推本表。  
矩阵清单与采集序：[`F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md`](F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md)。
