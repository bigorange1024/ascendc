# scripts/ascend950 — 950 轨专用（与 910 脚本隔离）

| 脚本 | 作用 |
|------|------|
| `use-cann91.sh` | `source` 激活 `~/Ascend91`；设 `ASCENDC_TRACK=ascend950` |
| `smoke-local.sh` | 本机 check + prepare 骨架（`kem`/`dsa`） |
| `sync-and-smoke-hidevlab.sh` | sync `ascend950-tests/` + 远端小 batch |
| `run-correctness-950pr.sh` | **950PR 正确性矩阵**（复用 `pqc.py test`；`DRY_RUN`/`PREPARE_ONLY`） |
| `run-perf-950pr.sh` | **950PR 性能扫描**（batch 扫点 → csv/json/md） |
| `collect-950pr-results.py` | 汇总 `run.json` 为可拉回产物 |

探针树与架构：[`../../ascend950-tests/INDEX.md`](../../ascend950-tests/INDEX.md) · [`../../ascend950-tests/STRUCTURE.md`](../../ascend950-tests/STRUCTURE.md)。

**禁止**对本目录调用 910 的 `run.sh -r cpu|sim|npu` 验收路径。

## 950PR（28 AIC）推荐命令

```bash
# 远端已 sync 且 CANN 9.1 + glibc≥Host 需求后：
source /usr/local/Ascend/cann/set_env.sh   # 以实机为准
export ASCEND_DEVICE_ID=0

# 正确性（小 batch）
bash scripts/ascend950/run-correctness-950pr.sh kem
bash scripts/ascend950/run-correctness-950pr.sh dsa

# 性能（推荐 suite：encaps768 + sign65 + verify65）
bash scripts/ascend950/run-perf-950pr.sh suite
# 拉回：ascend950-tests/probe-*/runs/950pr-perf-*/*.csv|json|md
```

本地无卡冒烟：

```bash
DRY_RUN=1 bash scripts/ascend950/run-correctness-950pr.sh
DRY_RUN=1 bash scripts/ascend950/run-perf-950pr.sh suite
PREPARE_ONLY=1 bash scripts/ascend950/run-correctness-950pr.sh kem
```
