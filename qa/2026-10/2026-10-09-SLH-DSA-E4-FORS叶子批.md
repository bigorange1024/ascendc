# 2026-10-09 — E4 FORS k 路叶子同层批

关键字：**FORS-BATCH-SIM** · k=33@128f · tick 430590 vs serial 512645（**+16%**）

## 实验

| 项 | 值 |
|----|-----|
| 探针 | `SLH_PROBE=fors_leaves` / `fors_leaves_serial` |
| 调度 | 1×PRF(batch=k) + 1×F(batch=k)；叶子 index=`i<<a`（vi=0） |
| 128f | k=33 · a=6 |
| 128s | k=14 · a=12（CPU PASS） |

## SIM tick（128f · 干净独占）

| 路径 | Total tick | 相对 |
|------|-----------:|------|
| `fors_leaves_serial`（66× batch=1） | **512645** | 1× |
| `fors_leaves`（2× batch=33） | **430590** | **≈1.191×**（省 **16.0%**） |

权威日志：
- `/opt/cursor/artifacts/e4-fors-sim-clean.log`
- `/opt/cursor/artifacts/e4-fors-serial-sim-clean.log`
- CPU：`e4-fors-cpu.log` · `e4-fors-128s-cpu.log`

## 解读

相对 WOTS leaf0（仅 +1.3%）：FORS 叶子层**无长串行 chain**，砖块摊销更能传导（~1.19×）。  
未做整棵 FORS 树 / auth path（层间仍禁伪批）；本刀钉同层叶子切面。

## CT

`C-SLHDSA-FORS-BATCH-SIM` → `tests_ok`；队首 → `C-SLHDSA-SIGN-VEC-SIM`（E5）。
