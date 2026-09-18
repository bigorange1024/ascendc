# qa/artifacts — 本仓库内的跑批证据目录

**一句话**：存放 SIM/NPU 矩阵、msprof、专题探针等**可复查的原始/半整理产物**（日志、`ticks.tsv`、SUMMARY、图），给纪要和 [`../active_metrics_summary.md`](../active_metrics_summary.md) 当附件。

| 是 | 不是 |
|----|------|
| 仓库路径 `qa/artifacts/`，你在工程里能直接打开 | 权威指标表（权威数字只写 `active_metrics_summary.md`） |
| 跑批脚本的默认落盘目标之一（见 `graph-tests/OPS12-RUNBOOK.md`） | Agent 临时目录；**禁止**把重要证据只写到机器私有路径 |

## 现有内容（示例）

| 子路径 | 来源 |
|--------|------|
| `ops12-sim-<stamp>/`、`ops12-SIM-REPORT.md` | `scripts/ops12_sim_matrix.sh` |
| `ops12-npu30-<stamp>/` | `scripts/cannlab/ops12_npu30_taskdur.sh` |
| `ntt-incubating-20260916/` | incubating cann-ntt / aiv-ntt CPU+SIM 验收日志 |
| `stable-ops12-512-768-sim/` | stable 512/768 SIM Part A/B（#交付#） |
| `stable-ops12-512-768-npu-20260918T162036Z/` | stable 512/768 NPU 正确性×5 + Σ Task Duration **24/24** |
| `stable-ops12-512-768-kem-rt-npu-20260918T165136Z/` | stable 512/768 KEM RT NPU **4/4** |
| `sim-pipe-encaps/` | Encaps 流水 msprof/SIM 证据（见子目录 INDEX） |

## 维护

- 新证据：**写入本目录**（或用例自带 `STATUS.md` / `sim_log/`），再在 `active_metrics_summary.md` / 当日纪要里**链过来**。
- **勿入库**：`ops12-live*`、`ops12-npu-live/`、waiter、未 stamp 的半截矩阵、`sim-pipe-encaps/` 大 dump（已在根 `.gitignore`）；见 `graph-tests/ML-KEM-CLOSEOUT.md`。
- 幽灵探针目录：`bash scripts/cleanup-ascendc-test-ghosts.sh --delete`。
