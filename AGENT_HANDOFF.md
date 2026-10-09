# AGENT_HANDOFF

**日期**：2026-10-09  
**分支**：`main`（本地；**勿 push**）  
**基线**：**`v1.0`**  
**机时**：HiDevLab **已关机**

## ★ 性能调查结论（WOTS）

干净 SIM 对照：

| 路径 | tick |
|------|-----:|
| device 标量 OneShot | **2995101**（最快） |
| hash-batch ProcessInline | 3322517（+10.9%） |
| device 批 ProcessInline | 3695537（+23.4%） |

**根因**：`ProcessInline`（UB GetValue 串行 ProcessOne）在 SIM 上重于 `Shake256OneShotSafe`；E1 的 1.77× 是同族摊销，不能外推「快过 OneShot」。  
纪要：`qa/2026-10/2026-10-09-SLH-DSA-WOTS批变慢根因.md`  
`SLH_WOTS_PK_BATCH` **默认改 OFF**。

## 下一任务

1. 真加速：降 ProcessInline 单条成本，或 NPU ΣTD 重测  
2. FORS E4 相对 OneShot 对照（可选）  
3. Sign SIM 前勿假设已加速  
4. **勿 push**
