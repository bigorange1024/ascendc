# HiDevLab 950PR 拉取清单（2026-11-06）

## 本包内容

| 路径 | 说明 |
|------|------|
| `stable-failfast/failfast-20261105T145141Z/` | ML-DSA aiv+cube **18/18** 全量日志 |
| `stable-failfast/failfast-20261105T173109Z/` | ML-DSA shard **9/9** |
| `stable-failfast/failfast-20261105T191140Z/` | SLH shake-only 18/18（修复中途） |
| `stable-failfast/failfast-20261105T191626Z/` | SLH **36/36** 全量日志 |
| `extracted/stable-ops-950-tio-extract.csv` | 自上述日志抽出的 T_io / T_pipe / wall |
| `extracted/950pr-correctness-allops-summary.json` | 第三方批处理正确性汇总 |
| `batch-job/950pr-suite-all_20261102_101516/` | 远端 suite-all job STATUS/REPORT/payload.log |
| `batch-perf-suite-all-local-copy/` | 本机已有 suite-all 主表 csv/json/md 副本 |
| `tmp-probe950/` | 远端控制台 nohup 日志 |

## 本机既有（未重复拉取）

| 路径 | 说明 |
|------|------|
| `/opt/cursor/artifacts/hidevlab-950pr-perf-suite-all-20261102-101604/` | 第三方批处理 **144/144** 性能 suite-all（完整） |
| `/opt/cursor/artifacts/hidevlab-950pr-perf-20261102-090700/` | 窄扫参考 |
| `/opt/cursor/artifacts/hidevlab-950pr-correctness-20261102-090013/` | 批处理正确性 |
| `ascend950-tests/PERF-950PR-2026-11-02.md` | 批处理 suite-all 峰值主表（ops/s） |
| `ascend950-tests/PERF-950PR-probe-stable-ops-lean.md` | 自研 stable lean 性能全表（ΣTD / T_pipe；中文列标题） |

## 未拉（故意）

- `probe-*-batch-950/runs/950pr-perf-*/**/lib/*.so`（约 1.6GB 二进制，无指标；指标已在 suite-all csv）
- 远端空目录 `ascend950-tests/runs/950pr-perf-suite-all-20261102-101604/`

## 机时

矩阵已停；正确性 + 批处理性能已落盘 → **可关机**。再开仅当：自研 stable 算子正式性能扫、扩 batch、或复测。
