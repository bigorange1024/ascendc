# AGENT_HANDOFF

**日期**：2026-10-09  
**分支**：`main`（本地多 commit；**勿 push**，除非用户授权）  
**基线**：**`v1.0`**  
**机时**：HiDevLab **已关机**

## ★ 最优实现（已验证 · SIM）

**栈上 `Shake256OneShotSafe` + `PermuteFast`**（device 默认）。

| 证据 | tick |
|------|-----:|
| Bridge OneShot 无拷贝×35 | **202421** |
| Bridge PI batch=35 | 245375（+21%） |
| device WOTS OneShot | **~3.00M** |
| device WOTS PI 批 | ~3.51M（+17%） |

`SLH_FORS_PRF_BATCH` / `SLH_WOTS_PK_BATCH` **默认 OFF**。  
结论：`qa/2026-10/2026-10-09-SLH-DSA-最优哈希路径结论.md`

## 下一任务（可选）

1. NPU ΣTD 验证 OneShot vs PI（机开后）  
2. Sign SIM 仅作正确性（非为批加速）  
3. 用户授权后再 push
