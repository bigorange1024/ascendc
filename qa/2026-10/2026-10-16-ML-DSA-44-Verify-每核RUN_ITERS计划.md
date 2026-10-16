# 2026-10-16 — ML-DSA-44 Verify · 每核多用例（RUN_ITERS）

关键字：**Verify-44** · **RUN_ITERS** · 每核串行多用例 · CANNLab 910B3 · **6/6 PASS**

## 选哪个算子

**stable ML-DSA-44 Verify AIV**（`stable-fips204-mldsa-verify-aiv-ntt-44`）

| 理由 | |
|------|--|
| 已有 `MULTI_INST × RUN_ITERS` 契约 | 无需改业务核 |
| 路径固定（无 Sign 拒采方差） | 读数稳 |
| 表6 已有 N=40、R=1 | 本次只扫 **R>1** |

说明：R = 同输入核内串行 Verify；与 SLH `BATCH_INST`（独立 I/O 槽）同形不同槽。阶段 0 回答「每核多跑几次、吞吐怎么变」。

## 元数据

| 项 | 值 |
|----|-----|
| 主机 | CANNLab Ascend910B3 · `ASCEND_DEVICE_ID=0` · `ts_ip=100.92.105.79` |
| tip | `e7f08c89` |
| stamp | `mldsa44_verify_run_iters_20261016T033051Z` |
| 脚本 | `scripts/hidevlab/mldsa44_verify_run_iters_lean.sh` |
| 结果 | **pass=6 fail=0** |
| 原始 | [`artifacts/2026-10-16-mldsa44-verify-run-iters/`](../../artifacts/2026-10-16-mldsa44-verify-run-iters/) · [`artifacts-mldsa44-verify-run-iters-results.tsv`](artifacts-mldsa44-verify-run-iters-results.tsv) |

## 结果 · N∈{8,40} × R∈{2,8,32}

口径：ΣTD µs；`ops/s=(N×R)/(ΣTD×1e-6)`；`mean_chip=ΣTD/(N×R)`（整片均摊）；核内单次约 `ΣTD/R`（满并行时）。

| N | R | ΣTD (µs) | mean_chip (µs) | ≈ΣTD/R (µs/核次) | ops/s |
|--:|--:|---------:|---------------:|-----------------:|------:|
| 8 | 2 | 1922.720 | 120.170 | 961.4 | 8322 |
| 8 | 8 | 7586.860 | 118.545 | 948.4 | 8436 |
| 8 | 32 | 30307.180 | 118.387 | 947.1 | 8447 |
| 40 | 2 | 1926.740 | 24.084 | 963.4 | 41521 |
| 40 | 8 | 7592.780 | 23.727 | 949.1 | 42145 |
| 40 | 32 | 30280.680 | 23.657 | 946.3 | 42271 |

对照表6（R=1）：Verify-44 AIV 单核 970.5 µs · 满核 N=40 ΣTD 983.7 µs · **40664** ops/s。

## 读数

- **R 加大后 ops/s 略升后平台**：N=40 时 41521→42271（相对表6 R=1 的 40664 约 **+4%**）；R=8 与 R=32 几乎同台。  
- **核内单次 ≈950–960 µs**，与表6 单核 ~970 µs 同量级；R≥8 已把 launch 固定开销摊薄。  
- **再加大 R 收益很小**：阶段 0 串行多用例不是算力加速旋钮。  
- 核间无同步；ΣTD 仍由并行 launch 墙钟决定。

## 复现

```bash
# Cursor 侧 sync 后
NS="8 40" RS="2 8 32" ROOT=/mnt/workspace/ascendc \
  bash scripts/hidevlab/mldsa44_verify_run_iters_lean.sh
```
