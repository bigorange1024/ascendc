> **作废对照（2026-11-02）**：本篇 HiDevLab 机为 **910B2**；µs **不入**性能表。政策与重测见 [`2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md`](2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md)。

# 2026-11-01 · FIPS204 ML-DSA 多核单用例分片 · NPU T_pipe（P0）

关键字：**dsa-shard** · **T_pipe** · Ascend**910B2** · **9/9 PASS** · 仅 shard@16

## 环境

- HiDevLab · `hidevlab-npu` · CANN 9.1.0 · **910B2**
- 脚本：`SKIP_LEAN=1 RUN_BASELINE=0` · `mldsa_shard_single_inst_npu.sh`
- Host：9 树补 `[T_pipe]`（末次 sync 后、最终 D2H 前）
- 产物：`/workspace/user_data/mldsa_shard_tpipe_20261101T1400Z`
- 本地：`/opt/cursor/artifacts/mldsa-ashard-npu-tpipe/`

## 结果（shard@16 · pass=9 fail=0）

| ps | op | launches | T_io (µs) | **T_pipe (µs)** | T_io−T_pipe |
|---:|----|---------:|----------:|----------------:|------------:|
| 44 | KeyGen | 5 | 884 | **849** | 35 |
| 65 | KeyGen | 5 | 960 | **923** | 37 |
| 87 | KeyGen | 5 | 1103 | **1064** | 39 |
| 44 | Sign | 3 | 2877 | **2855** | 22 |
| 65 | Sign | 3 | 2149 | **2127** | 22 |
| 87 | Sign | 3 | 2720 | **2696** | 24 |
| 44 | Verify | 3 | 1307 | **1284** | 23 |
| 65 | Verify | 3 | 1659 | **1637** | 22 |
| 87 | Verify | 3 | 2047 | **2024** | 23 |

## 读数

- **多-launch 主栏 = T_pipe**（本表）。T_io 旁注；本路径无构图。
- 最终标准输出 D2H ≈ **22–39 µs**（T_io−T_pipe）。
- **base N=1 未重测**（1-launch 主栏仍用既有 lean **ΣTD**，见同日 lean 篇）。
- 勿用 ΣTD_base / T_pipe_shard 当发布 η（形态/口径不同）；对照设备侧仍看 lean ΣTD 篇。

## 对照（旁注）

同日 lean：KeyGen ΣTD@16 ≈ 268 / 357 / 463 µs；本轮 T_pipe@16 ≈ 849 / 923 / 1064 µs → Host multi-launch 调度仍占大头（与 T_io 叙事一致，掐掉 D2H 后几乎不动）。
