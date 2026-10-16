# 2026-10-16 — ML-DSA-44 Verify · 每核多用例（RUN_ITERS）实验计划

关键字：**Verify-44** · **RUN_ITERS** · 每核串行多用例 · 非跨核同步 · CANNLab/HiDevLab

## 选哪个算子

**stable ML-DSA-44 Verify AIV**（`stable-fips204-mldsa-verify-aiv-ntt-44`）

| 理由 | |
|------|--|
| 已有 `MULTI_INST × RUN_ITERS` 契约 | 无需改业务核 |
| 路径固定（无 Sign 拒采方差） | 读数稳 |
| 表6 已有 N=40、R=1 | 本次只扫 **R>1** |

说明：本实验的 R 是「同输入核内串行 Verify」；与 SLH `BATCH_INST`（独立 I/O 槽）同形不同槽布局。阶段 0 足够回答「每核多跑几次、吞吐/ mean 怎么变」。

## 矩阵（上机连跑）

| 维 | 取值 |
|----|------|
| `MULTI_INST` N | **8 · 40**（跳过 N=1） |
| `RUN_ITERS` R | **2 · 8 · 32**（跳过 R=1：表6已有） |
| 正确性 | 每格 `run.sh -r npu` PASS 后再 lean |
| 口径 | ΣTD；`mean_µs=ΣTD/(N×R)`；`ops/s=(N×R)/(ΣTD×1e-6)` |

脚本：`scripts/hidevlab/mldsa44_verify_run_iters_lean.sh`

## 联机顺序

1. 用户开 CANNLab / HiDevLab 并 READY  
2. Agent `CONNECT_OK` → sync 用例树 + 脚本  
3. 跑上述矩阵 → 写 `OUT/SUMMARY.md` + 本日志补结果  
4. 本地 commit；**不**挂 keepalive

## 预期读数

- mean_µs 随 R 增大应趋近单次 Verify 成本（launch 固定开销被摊薄）  
- 核间不对齐不影响正确性；满核 ΣTD 仍由最慢核决定  
