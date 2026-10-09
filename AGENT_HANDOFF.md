# AGENT_HANDOFF

**日期**：2026-10-09  
**分支**：`main`（本地；**勿 push**）  
**基线**：**`v1.0`**  
**机时**：HiDevLab **已关机**

## ★ 公平对照结论（SIM）

| 对照 | OneShot | ProcessInline 批 | 结果 |
|------|--------:|------------------:|------|
| Bridge×35 | **236207** | 245514 | PI **+3.9% 更慢** |
| FORS leaves | **361721** | 430683 | PI **+19.1% 更慢** |

同族摊销仍在（FORS PI-batch vs PI-serial +16%），但 **打不过 OneShot**。  
纪要：`qa/2026-10/2026-10-09-SLH-DSA-OneShot公平对照.md`

## 下一任务

1. 降 `ProcessOne` 成本（uint64 吸收对齐 OneShot），或开 NPU ΣTD  
2. device 保持 OneShot 默认；批开关仅正确性  
3. **勿 push**
