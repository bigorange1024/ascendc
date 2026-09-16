# 12 算子运行手册（编一次 · 跑 N 次 · SIM/NPU）

## 契约

见 [`IO-CONTRACT-alg13-18.md`](IO-CONTRACT-alg13-18.md)。6 算法 × cann-ntt/aiv-ntt = 12 刀。

## 编一次跑 N 次

每个用例 `run.sh` 支持：

```bash
# 编译 + 连跑 3 轮（同二进制；默认保留 golden_*）
SIM_DIRECT=1 RUN_ROUNDS=3 bash run.sh -r sim -v Ascend910B4

# 已编译过：跳过 cmake，再跑 10 轮
SIM_DIRECT=1 SKIP_BUILD=1 RUN_ROUNDS=10 bash run.sh -r sim -v Ascend910B4

# 每轮重刷输入（仍不重编译）
SIM_DIRECT=1 SKIP_BUILD=1 RUN_ROUNDS=5 GEN_DATA_EACH_ROUND=1 bash run.sh -r sim -v Ascend910B4
```

## 一键矩阵

```bash
# SIM
RUN_ROUNDS=2 bash scripts/ops12_sim_matrix.sh
# 结果：qa/artifacts/ops12-sim-<stamp>/{ticks.tsv,SUMMARY.md,*-sim.log}

# NPU（CANNLab）：编一次×30 + 每算子 1× lean msprof（Σ Task Duration）
RUN_ROUNDS=30 bash scripts/cannlab/ops12_npu30_taskdur.sh
# 结果：qa/artifacts/ops12-npu30-<stamp>/ 与 /mnt/workspace/ops12_npu30_*
```

## NPU 性能口径（2026-09-14 锁）

- **主指标**：`e2e_compute_us = Σ Task Duration`（`op_summary`）
- **禁止**：host `[wall_sec]` 当作性能
- **门禁**：`SKIP_BUILD`×30 正确性 + hang=0；再采 lean msprof
- **登记表**：[`qa/active_metrics_summary.md`](../qa/active_metrics_summary.md)（§A SIM · §B NPU）
- **纪要**：[`qa/2026-09/2026-09-14-ops12-npu30-task-duration.md`](../qa/2026-09/2026-09-14-ops12-npu30-task-duration.md)

最新实测（910B3，hang=0）：cann Encrypt/Encaps ≈ **577 / 606 µs**；aiv ≈ **1198 / 1253 µs**。

## 垃圾 / 无效编译清理

各用例目录可安全删除（下次 `run.sh` 会重建）：

- `build/`、`out/`、根目录 `ascendc_kernels_bbit`
- `sim_log/`（CaModel instr/dcache dump，可达数百 MB～GB）

`scripts/camodel_sim_log.sh` 默认在 source / collect 后 **purge `sim_log/*.dump`**；调试保留 dump 时设 `KEEP_SIM_DUMPS=1`。

生产输入保留：`d.bin` / `dz.bin` / `r.bin` 等契约文件与 `output/golden_*`。过时名 `coins.bin` / `seed_d.bin` 不应出现在生产路径（仅 Host 夹具内部或旧 2-launch）。
