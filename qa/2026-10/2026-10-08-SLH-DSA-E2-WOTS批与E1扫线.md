# 2026-10-08 — E1 batch 扫线 + E2/E3 WOTS leaf0 批调度

关键字：**batch 效率** · **WOTS-BATCH-SIM** · tick 3322303 vs 标量 3365080 · 过夜工程

## E1 Bridge 扩展扫线（SIM）

见 [`/opt/cursor/artifacts/e1-batch-efficiency.md`](/opt/cursor/artifacts/e1-batch-efficiency.md) · CSV `e1-batch-sweep.csv`。

结论：batch 越大 per_msg 越低，32–64 趋于 ~6900（相对 batch=1 约 **1.76–1.77×**）。

## E2/E3 WOTS leaf0 批调度

| 项 | 值 |
|----|-----|
| 探针 | `SLH_PROBE=wots_leaf0` @ `probe-f205-slhdsa-shake-hash-batch` |
| 调度 | 1×PRF(batch=35) + 15×F(batch=35) + 1×T |
| CPU | PASS（pk 对齐 liboqs） |
| SIM tick | **3322365**（干净独占重跑） |
| 标量基线 | 3365080（device `SLH_MODE=wots` 128f） |
| 加速 | **≈1.013×**（省 1.27%） |

权威日志：`/opt/cursor/artifacts/e2-wots-sim-clean.log`（含 `[verify] PASS` + `[SUCCESS] … sim`）· CPU：`e2-wots-cpu.log`  
E1 扫线干净补跑：`e1-sim-clean-batch32.log` / `e1-sim-clean-batch48.log`（初扫曾与并发竞态，已作废）

## 工程解读

- 砖块层 batch 优势明确；挂进 WOTS 后被 **chain 深度串行（w−1=15）** 稀释。
- 仍优于标量全路径，说明批 XOF 路径在 leaf0 上**值得保留**。
- 下一刀：FORS 同层批（k=33 @128f，无长 chain）预期摊销更明显。
