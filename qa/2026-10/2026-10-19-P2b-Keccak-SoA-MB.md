# 2026-10-19 · P2b Keccak-f SoA multi-buffer（L=2/4）· **KILL**

## 命题

单核 L 路同步置换能否超过串行 OneShot（对照 `L×PermuteFast` 语义由 SoA 一轮置换承担）。

| 项 | 值 |
|----|-----|
| 砖块 | `keccak_f1600_mb.hpp` · `PermuteFastMb<L>` |
| 探针 | `bridge_oneshot_mb` · `SLH_MB_L∈{2,4}` |
| 对照 | `bridge_oneshot` |
| 闸门 | vs_oneshot = ΣTD_oneshot/ΣTD_mb ≥ **1.05** |
| stamp | `p2b_oneshot_mb_npu_20261019T121400Z` · tip `9800623a` |
| 机 | CANNLab Ascend910B3 |

## 正确性

| 环境 | L=2 | L=4 |
|------|-----|-----|
| Cloud CPU · batch=35 | **PASS** | **PASS** |
| NPU corr+lean | **PASS** | **PASS** |

## lean ΣTD（batch=35 · 128f · 单核）

| tag | L | corr | ΣTD (µs) | vs_oneshot | HashF/s |
|-----|--:|------|---------:|-----------:|--------:|
| oneshot_l1 | 1 | PASS | **97.560** | 1.000 | **358754** |
| mb_l2 | 2 | PASS | 220.200 | **0.443** | 158946 |
| mb_l4 | 4 | PASS | 271.340 | **0.360** | 128989 |

## 决策 · **KILL**

- SoA MB **慢于**串行 OneShot（L=2 仅 0.44×，L=4 更差）。  
- 与 SHA2 MB kill 同结论：算法级 lane 并行在本栈/编译器路径无收益。  
- **不**再加深 L、不进 examples/stable。  
- 吞吐主路径仍是 **P2a 多 AIV 分片**（NPU η≈4.5 @N=7；满核独立 oneshot 上界 ~1.22e7 HashF/s）。

原始：`/opt/cursor/artifacts/p2b_oneshot_mb_npu/`。

## 锚点

[`2026-10-19-吞吐向哈希下一步-决策.md`](2026-10-19-吞吐向哈希下一步-决策.md) · P2a NPU [`2026-10-19-P2a-多AIV分片OneShot-NPU.md`](2026-10-19-P2a-多AIV分片OneShot-NPU.md)
