# Ascend950PR · 流程债门禁（GATE）

跨 Host launch / shard 路径上曾出现「正确性矩阵绿、真实分片挂死或静默错」——根因是**流程债**，不是单点漏改。本文件固化门禁；新发现的问题类必须推广到矩阵与静态检查。

## 已固化的问题类

| ID | 现象 | 根因 | 修复 / 门禁 |
|----|------|------|-------------|
| G1 | DSA sign a-shard hang；verify false-reject；keygen pk mismatch | 950PR 上 launch A 标量 `__gm__` / `CopyLocalToGm` 对 launch B 不可见 | kernel：`CopyWordsToGm` / `StorePolyToGm`；静态：`scripts/check_cross_launch_gm_950.py` |
| G2 | failfast `dsa-shard9` 假绿 | `run.sh` 默认 `DSA_*_SHARD=0`，矩阵未导出分片 env | `run-matrix-failfast.sh`：`shard_env_for` + 日志断言 `A_SHARD=1` / `POLY_SHARD=1` |
| G3 | lean `SKIP_BUILD` 凭 `[OK]`/`[T_io]` 记 PASS | 跳过 `run.sh` 内 `verify_result.py` | `REQUIRE_VERIFY=1`（默认）：二进制后补跑 verify |

## 怎么跑

```bash
# 仅静态门禁（本地 / CI 前置，不需 NPU）
bash scripts/run-matrix-failfast.sh lint
# 等价
python3 scripts/check_cross_launch_gm_950.py

# 正确性：shard 用例会强制 POLY/A_SHARD + MULTI_INST=DSA_SHARD_N
bash scripts/run-matrix-failfast.sh dsa-shard9

# 性能：SKIP_BUILD 也跑 host verify
REQUIRE_VERIFY=1 bash scripts/run-perf-lean-950pr.sh shard
```

## 推广规则（以后再发现 bug）

1. **先修同类全部用例**（本仓库已对 sign/verify/keygen shard 做完 G1）。
2. **加可自动检查的门禁**（静态扫描 / runner 断言 / verify 强制），禁止只改文档。
3. **在本表追加一行**，并在 `STATUS.md` 记一笔。
4. failfast / lean 任一路径不得再出现「默认关分片却宣称 shard PASS」。

## 静态检查范围

`check_cross_launch_gm_950.py` 识别多 launch 用例（`kPhase*` / `*_SHARD` / 多次 `Launch`），对 Prep/Shard/Store* 辅助函数中仍用 `CopyLocalToGm` / `wsBytes[i]=` 且未见 `CopyWordsToGm`/`StorePolyToGm` 的路径报 FAIL。

## 上板闭环（2026-11-06 · HiDevLab `100.107.12.124`）

| 实验 | stamp | 结果 |
|------|-------|------|
| failfast `dsa-shard9` | `failfast-shard9-gate-20261106T033900Z` | **9/9**（`A_SHARD/POLY=1` N=16） |
| lean `shard` + `REQUIRE_VERIFY` | `perf-lean-shard-verify-20261106T035617Z` | **9/9** |
| lean `slh-shard` | `perf-lean-slh-shard-verify-20261106T040105Z` | **36/36** |

性能全表（中文列标题）：[`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md)
