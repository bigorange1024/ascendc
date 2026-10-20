# 2026-10-20 · liboqs 单线程 C ref vs NPU V2（粗对比结论）

关键字：**liboqs** · **slh_dsa_c** · 单线程墙钟 · Ascend910B3 ΣTD · V2 多核单用例

## 口径

| 侧 | 定义 |
|----|------|
| **liboqs portable ref** | `thirdparty/liboqs/.../slh_dsa_c` 纯 C，`-O2 -fno-tree-vectorize`，`taskset -c 0`，墙钟 µs（Cloud 主机 Intel Xeon ×4 / KVM） |
| **NPU ON / V2@N35** | Ascend910B3 · msprof **ΣTD**；V2=`SLH_*_SHARD` Host 多 launch（墙钟通常 ≥ ΣTD） |
| 限制 | **跨平台数量级**对比，非同机头对头 |

旁证：本树 `liboqs.so`（SHA3 AVX2/AVX512VL、SHA2→OpenSSL）与 portable 同量级。

原始墙钟：[`../artifacts/`](../artifacts/) 本地采点见 agent artifacts `liboqs_slh_portable_ref_wallbench.txt` / `liboqs_vs_npu_v2_compare.md`（会话产物）。NPU 矩阵：[`2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`](2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md) · [`2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md`](2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md)。

## 量级（portable ref · 摘录）

| | SHAKE-128f | SHAKE-128s | SHA2-128f | SHA2-128s |
|--|----------:|----------:|----------:|----------:|
| KeyGen | 2.6 ms | 183 ms | 1.6 ms | 113 ms |
| Sign | 66 ms | 1.1 s | 39 ms | 0.81 s |
| Verify | 3.8 ms | 1.3 ms | 2.3 ms | 0.7 ms |

## 结论（记档）

1. **NPU 单核 ON 相对 x86 ref 慢约 5×–16×**（设备单核哈希路径）。V2 相对 ON 的 −60%~−95% 很大一部分是在「追 CPU」。
2. **V2@N35 vs liboqs 单线程**：优势主要在 **KeyGen（约 1×–4×）**；**Sign / Verify 多数参数上 CPU ref 更快或持平**（且 V2 为 ΣTD，Host launch 税未计入）。
3. **取向**：V2 对「本树 NPU 单核」延迟目标成立；要对齐/超过 **x86 liboqs 单线程 C ref**，Sign/Verify 仍需减 launch 或提高片内并行。

## SHAKE 对照表（µs）

| 参数·算子 | liboqs ref | NPU ON | NPU V2@N35 | ref÷V2 |
|-----------|----------:|-------:|-----------:|-------:|
| 128f KeyGen | 2598 | 14518 | **746** | 3.5× |
| 128f Sign | 65598 | 351798 | 84341 | 0.78× |
| 128f Verify | 3811 | 22254 | 3604 | ≈1× |
| 128s KeyGen | 182813 | 929509 | **45788** | 4.0× |
| 128s Sign | 1123389 | 7233129 | 990635 | ≈1.1× |
| 128s Verify | 1288 | 7850 | 1765 | 0.73× |
| 192f Sign | 99782 | 647239 | 203338 | 0.49× |
| 256f Sign | 139418 | 1364817 | 364119 | 0.38× |

SHA2 同趋势（Sign/Verify 上 CPU 往往更明显）。全表见会话 compare 产物。
