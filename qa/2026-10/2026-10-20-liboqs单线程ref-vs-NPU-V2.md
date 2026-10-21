# 2026-10-20 · liboqs 单线程 C ref vs NPU V2（粗对比结论）

关键字：**liboqs** · **slh_dsa_c** · **纯 `-O3`** · 单线程墙钟 · Ascend910B3 ΣTD · V2 多核单用例

## ⚠ 发布纪律（必读）

| 规则 | 说明 |
|------|------|
| **唯一对外 CPU 口径** | 本页表格 = **纯 `gcc -O3 -std=c11`** · `taskset -c 0` · **经同机多轮复核** |
| **已作废、禁止引用** | 同会话更早一版 portable 墙钟（例：SHAKE-128f Sign **~66 ms** / KeyGen **~2.6 ms**）。同机用相同 `-O2 -fno-tree-vectorize` 重跑已回到 **~33 ms / ~1.4 ms** → 旧数是 **KVM 卡顿/抢占**，**不是**真实算法性能 |
| **勿把会话草稿当盖章** | `/opt/cursor/artifacts/liboqs_slh_portable_ref_wallbench.txt`（首轮）及任何写有 prior≈2× 慢的草稿 **不得**写进对外材料 |
| **上表前门槛** | 同二进制 **≥3 轮**；关键格（128f Sign 等）轮间散差 **>10%** 则整表作废重采；记录 `cc` 行与 tip |

同机 A/B 证据（三变体×三轮，128f/128s）：会话产物 `liboqs_o3_variants_ab.txt` —— 纯 O3 ≈ 夹紧 O3 ≈ 当日 O2（差约 2%），与「首轮 2× 慢」无关。

## 口径（对外主口径）

| 侧 | 定义 |
|----|------|
| **liboqs portable ref** | `thirdparty/liboqs/.../slh_dsa_c` 纯 C **直编**；**仅** `gcc -O3 -std=c11`；`taskset -c 0`；墙钟 µs |
| **NPU ON / V2@N35** | Ascend910B3 · msprof **ΣTD**；V2=`SLH_*_SHARD`（跨平台，非同机） |
| 主机 | Cloud agent · Intel Xeon ×4 / KVM（墙钟易受 steal 影响，故必须多轮） |

NPU 矩阵：[`2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`](2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md) · [`2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md`](2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md)。

## 量级（纯 `-O3` · 已复核 · 摘录）

| | SHAKE-128f | SHAKE-128s | SHA2-128f | SHA2-128s |
|--|----------:|----------:|----------:|----------:|
| KeyGen | **1.4 ms** | **91 ms** | 0.86 ms | 54 ms |
| Sign | **33 ms** | **690 ms** | 20 ms | 412 ms |
| Verify | **1.9 ms** | **0.68 ms** | 1.2 ms | 0.40 ms |

## 结论（在复核口径下）

1. **NPU 单核 ON 相对纯 `-O3` x86 ref 慢约 10×–16×**。V2 相对 ON 的大幅下降，有一半是在「追 CPU」。
2. **V2@N35 vs 纯 `-O3` liboqs**：KeyGen 多数仍 V2 更快（约 1×–2×）；**Sign / Verify 多数参数上纯 `-O3` CPU 更快**（且 V2 为 ΣTD）。
3. **取向**：V2 对本树 NPU 单核成立；要对齐纯 `-O3` 单线程 C ref，Sign/Verify 仍需减 launch / 提高片内并行。

## SHAKE 对照表（µs · 纯 O3 · 可引用）

| 参数·算子 | liboqs 纯O3 | NPU ON | NPU V2@N35 | O3÷V2 |
|-----------|------------:|-------:|-----------:|------:|
| 128f KeyGen | 1411 | 14518 | **746** | 1.89× |
| 128f Sign | 33226 | 351798 | 84341 | 0.39× |
| 128f Verify | 1922 | 22254 | 3604 | 0.53× |
| 128s KeyGen | 91183 | 929509 | **45788** | 1.99× |
| 128s Sign | 689566 | 7233129 | 990635 | 0.70× |
| 128s Verify | 680 | 7850 | 1765 | 0.39× |
| 192f Sign | 54251 | 647239 | 203338 | 0.27× |
| 256f Sign | 112370 | 1364817 | 364119 | 0.31× |

## SHA2 对照表（µs · 纯 O3 · 摘录 · 可引用）

| 参数·算子 | liboqs 纯O3 | NPU ON | NPU V2@N35 | O3÷V2 |
|-----------|------------:|-------:|-----------:|------:|
| 128f KeyGen | 861 | 12987 | **788** | 1.09× |
| 128f Sign | 19976 | 318189 | 71159 | 0.28× |
| 128f Verify | 1218 | 19227 | 3709 | 0.33× |
| 128s Sign | 412485 | 6624172 | 877379 | 0.47× |

全参数复核稿：`liboqs_pure_o3_vs_npu_v2.md` / `liboqs_slh_pure_o3_wallbench.txt`（纯 O3 跑次；**不要**用带 `portable_ref` 旧文件名的首轮稿）。
