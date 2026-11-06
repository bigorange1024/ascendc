# STATUS — probe-stable-ops-950

| 日期 | 状态 |
|------|------|
| 2026-11-06 | **满核重测就绪（未上板）**：cube Host `MULTI_INST` 上限 20→**28**；lean 默认 AIV**56**/Cube**28**/SLH_SHARD**56**；新 mode `mc950`（108 jobs；拒 910 核数；默认 `SKIP_BUILD=0`；PKE 已剔出 fullchip）。开 950PR 后跑 `bash .../run-perf-lean-950pr.sh mc950`。 |
| 2026-11-06 | **性能表**：[`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md)（中文列标题；§5/§8 门禁重测；§1–4/§6–7=`20261105T205059Z` 仍为 910 核数欠填）。**待 mc950 换表**。 |
| 2026-11-06 | **门禁上板闭环**：HiDevLab `100.107.12.124`。`dsa-shard9` **9/9**（真实 `A_SHARD/POLY=1` `MULTI_INST=16`，stamp `failfast-shard9-gate-20261106T033900Z`）；lean DSA shard+`REQUIRE_VERIFY` **9/9**（`perf-lean-shard-verify-20261106T035617Z`）；lean SLH shard+verify **36/36**（`perf-lean-slh-shard-verify-20261106T040105Z`）。NPU 已空闲。**未 push**。 |
| 2026-11-06 | **流程债门禁落地**：[`GATE_950.md`](GATE_950.md) + `scripts/check_cross_launch_gm_950.py`；failfast 强制 shard env + 日志断言；lean `REQUIRE_VERIFY=1`。**未 push**。 |
| 2026-11-06 | **lean 性能 225/225**：stamp `perf-lean-20261105T205059Z`；现表见 [`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md)。sign a-shard 跨 launch GM 写已修（`3adcc3de`）。**未 push**。 |
| 2026-11-05 | **全量正确性 PASS（99）**：kem-ops12 36 + dsa18 18 + dsa-shard9 9 + slh36 36。**注**：当日 dsa-shard9 为 `A_SHARD=0` 假绿；已由本日记门禁重跑纠正。**未 push**。 |

## 矩阵结果

| mode | 用例 | stamp | 结果 |
|------|------|-------|------|
| `kem-ops12` | 36 | `failfast-20261105T104527Z` | **36/36 PASS** |
| `dsa18` | 18 | `failfast-20261105T145141Z` | **18/18 PASS** |
| `dsa-shard9` | 9 | `failfast-20261105T173109Z` | **9/9 PASS（假绿：A_SHARD=0）** |
| `dsa-shard9`（门禁） | 9 | `failfast-shard9-gate-20261106T033900Z` | **9/9 PASS（A_SHARD/POLY=1 N=16）** |
| `slh36` | 36 | `failfast-20261105T191626Z` | **36/36 PASS** |

## 950 适配要点（相对 stable/910）

| 族 | 问题 | 修复 |
|----|------|------|
| ML-KEM AIV | Fix-D1：Basemul/InvNtt/Duplicate 首用冷路径 | 正式 matvec 前丢弃预热 |
| ML-KEM cube MIX | 裸 `__gm__` TraceMark/标量写 Host 不可见 | UB DataCopy RMW |
| ML-DSA AIV | 向量 `MlDsaDecompose` 系统性错（非 Fix-D1） | Gather-INTT + 标量 Caddq/Decompose；verify UseHint 同理 |
| SLH-DSA AIV | 错 arch（c220→c310）；裸 GM I/O；栈/FORS 缓冲与 ForsNode 同活溢出 | dav-c310-vec；DataCopy Gm；`kMax*` 钉死；FORS OneTree 流式 |
| ML-DSA aiv-ntt-shard（sign/verify/keygen） | 跨 Host launch 标量 `__gm__`/`CopyLocalToGm` 对下一 launch 不可见 | 一律 `CopyWordsToGm`（sign `3adcc3de`；verify/keygen `cd5904c7`）；静态门禁见 `GATE_950.md` G1 |
| 矩阵 / lean 流程 | failfast 未导出 shard env；lean SKIP_BUILD 跳过 verify | G2/G3：`run-matrix-failfast.sh` + `REQUIRE_VERIFY` |

## Host 依赖

`sync_paths` 排除 `thirdparty/` → 单独同步 ACVP：

- `thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-*`
- `thirdparty/liboqs/tests/ACVP_Vectors/SLH-DSA-*`

## 下一步

1. **用户开 950PR** → `bash ascend950-tests/probe-stable-ops-950/scripts/run-perf-lean-950pr.sh mc950` → 用新 TSV 换 [`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md) §2/§4/§7/§8。  
2. RegTensor 单独立项。

## 已拉取（2026-11-06）

- 绿跑 failfast 日志 → `runs/failfast-20261105T{145141,173109,191140,191626}Z/` + artifacts `hidevlab-950pr-pull-20261106/`
- T_io 抽出 → `results/stable-ops-950-tio-extract.csv`（81 条）
- lean 性能 TSV/表 → `results/perf-lean-*.tsv` · [`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md)
- 批处理 suite-all 性能本机已有：`/opt/cursor/artifacts/hidevlab-950pr-perf-suite-all-20261102-101604/`
- **服务器：矩阵已停，可关机**
