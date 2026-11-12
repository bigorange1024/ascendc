# STATUS — probe-stable-ops-950

| 日期 | 状态 |
|------|------|
| 2026-11-06 | **`mc950` 真满核闭环（服务器已关）**：HiDevLab `100.107.12.124` · stamp [`perf-lean-mc950-20261106T110717Z`](results/perf-lean-mc950-20261106T110717Z.tsv) · **108/108 PASS**（AIV**56**/Cube**28**/SLH_SHARD**56**）。PERF [`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md) §2/§4/§7/§8 已换表并补 η。 |
| 2026-11-06 | **满核脚本**：cube Host cap 20→28；mode `mc950`；拒 910 核数 40/20/35；PKE 剔出 fullchip（无 `MULTI_INST`）。 |
| 2026-11-06 | **门禁上板**：`dsa-shard9` **9/9**（真分片 N=16）；lean DSA shard **9/9**；旧 SLH shard@35 **36/36**（已被 §8 @56 取代）。 |
| 2026-11-06 | **流程债门禁**：[`GATE_950.md`](GATE_950.md) + `check_cross_launch_gm_950.py`；failfast 强制 shard env；lean `REQUIRE_VERIFY=1`。 |
| 2026-11-05 | **全量正确性 PASS（99）**：kem36+dsa18+dsa-shard9+slh36。当日 dsa-shard 假绿已纠正。 |

## 矩阵结果

| mode | 用例 | stamp | 结果 |
|------|------|-------|------|
| `kem-ops12` | 36 | `failfast-20261105T104527Z` | **36/36 PASS** |
| `dsa18` | 18 | `failfast-20261105T145141Z` | **18/18 PASS** |
| `dsa-shard9`（门禁） | 9 | `failfast-shard9-gate-20261106T033900Z` | **9/9 PASS**（A_SHARD/POLY=1 N=16） |
| `slh36` | 36 | `failfast-20261105T191626Z` | **36/36 PASS** |
| **`mc950` 真满核** | **108** | **`perf-lean-mc950-20261106T110717Z`** | **108/108 PASS**（AIV56/Cube28/SLH56） |

## lean 性能表章节 ↔ stamp

| 章节 | 口径 | stamp |
|------|------|-------|
| §1 / §3 / §6 | MI=1 ΣTD | `perf-lean-20261105T205059Z` |
| §2 / §4 / §7 | 真满核 ΣTD @56/28 | `perf-lean-mc950-20261106T110717Z` |
| §5 | DSA shard T_pipe @16 | `perf-lean-shard-verify-20261106T035617Z` |
| §8 | SLH SHARD+图 T_pipe @56 | `perf-lean-mc950-20261106T110717Z` |

表：[`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md)

## 950 适配要点（相对 stable/910）

| 族 | 问题 | 修复 |
|----|------|------|
| ML-KEM AIV | Fix-D1：Basemul/InvNtt/Duplicate 首用冷路径 | 正式 matvec 前丢弃预热 |
| ML-KEM cube MIX | 裸 `__gm__` TraceMark/标量写 Host 不可见 | UB DataCopy RMW |
| ML-DSA AIV | 向量 `MlDsaDecompose` 系统性错（非 Fix-D1） | Gather-INTT + 标量 Caddq/Decompose；verify UseHint 同理 |
| SLH-DSA AIV | 错 arch（c220→c310）；裸 GM I/O；栈/FORS 缓冲与 ForsNode 同活溢出 | dav-c310-vec；DataCopy Gm；`kMax*` 钉死；FORS OneTree 流式 |
| ML-DSA aiv-ntt-shard | 跨 Host launch 标量 GM 对下一 launch 不可见 | `CopyWordsToGm`；门禁 `GATE_950.md` G1 |
| 满核核数 | 曾误用 910B3 N=40/20/35 | `mc950` 默认 56/28/56；cube Host cap≤28 |

## Host 依赖

`sync_paths` 排除 `thirdparty/` → 单独同步 ACVP：

- `thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-*`
- `thirdparty/liboqs/tests/ACVP_Vectors/SLH-DSA-*`

## 下一步

1. RegTensor 单独立项。  
2. DSA shard 保持 N=16 设计宽（非真满核口径）。

## 已拉取

- lean 真满核 TSV → `results/perf-lean-mc950-20261106T110717Z.tsv`
- MI=1 / DSA shard 历史 TSV → `results/perf-lean-*.tsv`
- **服务器已关闭**（用户 2026-11-06/07）
