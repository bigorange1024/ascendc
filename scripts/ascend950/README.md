# scripts/ascend950 — 950 轨专用（与 910 脚本隔离）

| 脚本 | 作用 |
|------|------|
| `use-cann91.sh` | `source` 激活 `~/Ascend91`；设 `ASCENDC_TRACK=ascend950` |
| `smoke-local.sh` | 本机 check + prepare 骨架（`kem`/`dsa`） |
| `sync-and-smoke-hidevlab.sh` | sync `ascend950-tests/` + 远端小 batch |
| `run-correctness-950pr.sh` | **950PR 正确性矩阵**（复用 `pqc.py test`；`DRY_RUN`/`PREPARE_ONLY`） |
| `run-perf-950pr.sh` | **950PR 性能扫描**（batch 扫点 → csv/json/md） |
| `collect-950pr-results.py` | 汇总 `run.json` 为可拉回产物 |
| `host_glibc235_rebind.py` | 将 Host ELF 的 `__isoc23_strtol@GLIBC_2.38` 重绑到 `strtol@2.2.5`（22.04） |
| `patch-runtime-glibc235.sh` | 对两探针 `runtime.tar.gz` 内 Host 批量重绑并写回 |
| `mldsa_cube_sign_verify_remeasure_950pr.sh` | 设备 ExpandA 后 Cube Sign/Verify 正确性 + lean ΣTD 重测（`dsa-cube-sv`；写回 PERF lean §3/§4） |

探针树与架构：[`../../ascend950-tests/INDEX.md`](../../ascend950-tests/INDEX.md) · [`../../ascend950-tests/STRUCTURE.md`](../../ascend950-tests/STRUCTURE.md)。

**禁止**对本目录调用 910 的 `run.sh -r cpu|sim|npu` 验收路径。

## 950PR（28 AIC）推荐命令

```bash
# 若 runtime 仍是旧包：bash scripts/ascend950/patch-runtime-glibc235.sh
# 远端已 sync 且 CANN 9.1 后（Host 经 rebind 后 Ubuntu 22.04/glibc 2.35 可用）：
source /usr/local/Ascend/cann/set_env.sh   # 以实机为准
export ASCEND_DEVICE_ID=0

# 正确性（小 batch）
bash scripts/ascend950/run-correctness-950pr.sh kem
bash scripts/ascend950/run-correctness-950pr.sh dsa

# 性能（默认/推荐 = 全算子 suite-all；用户要求「全部算子都要测性能」）
bash scripts/ascend950/run-perf-950pr.sh              # = suite / suite-all
bash scripts/ascend950/run-perf-950pr.sh suite-all
#   ML-KEM：keygen/encaps/decaps × 512/768/1024 × 默认 batch 列表
#   ML-DSA：keygen/sign/verify × 44/65/87 × 默认 batch 列表
# 窄扫（仅冒烟，不可替代全算子验收；旧 mid 口径）：
bash scripts/ascend950/run-perf-950pr.sh suite-smoke  # = suite-mid：encaps768+sign65+verify65
# 拉回：
#   ascend950-tests/probe-*/runs/950pr-perf-*/*.csv|json|md
#   ascend950-tests/runs/950pr-perf-suite-all-<ts>/perf-suite-all.*
```

本地无卡冒烟：

```bash
DRY_RUN=1 bash scripts/ascend950/run-correctness-950pr.sh
DRY_RUN=1 bash scripts/ascend950/run-perf-950pr.sh suite-all
DRY_RUN=1 bash scripts/ascend950/run-perf-950pr.sh suite-smoke
PREPARE_ONLY=1 bash scripts/ascend950/run-correctness-950pr.sh kem
```

## Cube Sign/Verify · ExpandA 后重测（HiDevLab 950PR）

旧 lean PERF 表 Cube Sign/Verify 含 Host-Â 捷径，须整栏刷新（计划：[F204-950PR](../../docs/notes/F204-ML-DSA-cube-ExpandA-950PR重测计划.md)）。

```bash
# 本机干跑（无卡）
bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh --check-paths

# 卡上（已 source CANN 9.1）
SKIP_BUILD=0 bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh
# 等价：SKIP_BUILD=0 bash ascend950-tests/probe-stable-ops-950/scripts/run-perf-lean-950pr.sh dsa-cube-sv
```
