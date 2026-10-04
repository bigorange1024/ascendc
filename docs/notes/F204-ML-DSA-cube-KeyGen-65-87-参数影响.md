# F204 · ML-DSA KeyGen cube · 65/87 相对 44 参数影响（W2 续）

**日期**：2026-10-03  
**约束**：禁 87 硬套 44/65；禁 aiv-ntt；1-launch MIX 壳复用 44 已证路径。

## 对照表

| 项 | 44（已齐） | 65（本刀） | 87（随后） | Cube 影响 |
|----|------------|------------|------------|-----------|
| \((k,\ell)\) | (4,4) | **(6,5)** | **(8,7)** | pad→16 仍覆盖；`CopyPolysPad16(nPoly=kL/kK)` |
| \(\eta\) | 2 | **4** | 2 | **不改** Cube；改 `RejEta`/`PolyUniformEta`/`PolyEtaPack` |
| `POLYETA` | 96 | **128** | 96 | sk 长度 |
| pk / sk | 1312 / 2560 | **1952 / 4032** | **2592 / 4896** | Host IO |
| NTT 批 | ℓ=4 | ℓ=5 | ℓ=7 | 同 `polyCount=16` tiling |
| INTT 批 | k=4 | k=6 | k=8 | 同 |
| q,n,d,BAT | 同 | 同 | 同 | **可复用** vendor cube_ntt + LUT gen |

## 可复用 / 须重证 / 须新开

| 类别 | 内容 |
|------|------|
| **可复用** | `kg_fused_1` 相位与 SyncAll/DCCI；`CubeNtt`；`gen_cube_luts.py`（batch=16）；Host 1-launch |
| **须重证** | 65：η=4 采样/打包（对照 aiv-65，**不**链 aiv-ntt）；65/87：k/ℓ 循环与 ACVP |
| **须新开** | 各参数组独立探针目录与 `params.hpp`；禁改 44 冒充 |

## 验收

每参数组：CPU+SIM ACVP tc0 pk/sk；记 SIM tick；再标 `tests_ok`。
