# AGENT_HANDOFF

**日期**：2026-10-10  
**分支**：`main`（无分叉）  
**基线**：**`v1.0`**  
**机时**：HiDevLab **已关机**

## ★ 单核最优（六组 SHAKE）

专文：`qa/2026-10/2026-10-10-SLH-DSA-SHAKE六参数单核OneShot矩阵.md`

| 模式 | 实现 | AIV | batch |
|------|------|----:|------:|
| 单用例 | OneShot+`PermuteFast` | 1 | 1 |
| Batch | 同引擎 N×循环 | 1 | **35**（统一） |

参数：128s/f · 192s/f · 256s/f；CPU+SIM **全 PASS**（见专文 tick 表）。

## 下一任务（可选）

1. NPU ΣTD：六参数单核 OneShot 单/批  
2. Sign SIM 正确性  
3. 多核 Process 后置
