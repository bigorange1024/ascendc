# 2026-11-06 — 950PR 门禁上板闭环（dsa-shard9 真分片 + lean REQUIRE_VERIFY）

关键字：**GATE_950** · **A_SHARD=1** · **POLY_SHARD=1** · **REQUIRE_VERIFY** · HiDevLab `100.107.12.124`

## 背景

历史 `failfast-20261105T173109Z` 的 dsa-shard9 日志证明为 **假绿**（全是 `A_SHARD=0` / `POLY=0`）。流程债门禁落地后需上板闭环。

## 结果

| 实验 | stamp | 结果 |
|------|-------|------|
| failfast `dsa-shard9` + 真实 shard env | `failfast-shard9-gate-20261106T033900Z` | **9/9 PASS**（日志 `A_SHARD=1` / `POLY_SHARD=1` `MULTI_INST=16`） |
| lean `shard` + `REQUIRE_VERIFY=1` | `perf-lean-shard-verify-20261106T035617Z` | **9/9 PASS**（SKIP_BUILD 后跑 `verify_result.py`） |
| lean `slh-shard` + verify | `perf-lean-slh-shard-verify-20261106T040105Z` | **36/36 PASS**（经 `run.sh` SUCCESS/verify） |

Artifacts：`/opt/cursor/artifacts/hidevlab-failfast-shard9-gate-20261106T033900Z/` · `hidevlab-lean-shard-verify-20261106T035617Z/` · `hidevlab-lean-slh-shard-verify-20261106T040105Z/`

## 结论

G2/G3 门禁有效；跨 launch GM 修复在真实分片路径上正确。NPU 测后空闲，可关机。

性能全表（中文列标题）：[`../../ascend950-tests/PERF-950PR-probe-stable-ops-lean.md`](../../ascend950-tests/PERF-950PR-probe-stable-ops-lean.md)
