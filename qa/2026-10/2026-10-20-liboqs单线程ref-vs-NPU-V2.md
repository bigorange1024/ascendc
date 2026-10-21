# 2026-10-21 · liboqs 单线程 C ref vs NPU stable V2

关键字：**liboqs** · **slh_dsa_c** · **仅 `-O3`** · 3 轮中位 · Ascend910B3 ΣTD

## 口径（唯一可引用）

| 侧 | 定义 |
|----|------|
| **CPU** | `thirdparty/liboqs/.../slh_dsa_c` 纯 C 直编；编译选项 **只有** `gcc -O3 -std=c11`（**禁止**再加 `-march=native` / `-mavx*` / `-maes` / `-msha` / `-mno-*` 等硬件相关开关） |
| **为何只认 `-O3`** | 机器 ISA 五花八门；基准应对「普通 `-O3` 可移植 C」负责，不绑某台机器的 AVX/AES-NI |
| **质控** | 测前看负载；`taskset -c 0`；**3 轮取中位数**；36/36 格轮间散差 **&lt;10%**（本轮 QC_PASS；load1≈0.17 起测） |
| **NPU** | Ascend910B3 · `examples/stable/slh-dsa/{shake,sha2}/…` · msprof **ΣTD** · V2=`SLH_*_SHARD` @N35 |
| 限制 | 跨平台数量级（x86 墙钟 vs NPU ΣTD），非同机头对头 |

本机核验：该 `cc` 行下二进制 **无** `ymm`/`aesenc`/`sha256rnd`（gcc 默认 `-march=x86-64` 泛型路径；SLH 亦无 AES 代码）。

原始：`liboqs_slh_pure_o3_only_wallbench.txt` · 中位 `liboqs_slh_pure_o3_only_median.tsv` · 对照 `liboqs_pure_o3_only_vs_npu_stable.md`。

NPU 矩阵：[`2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`](2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md) · [`2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md`](2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md)。

## 量级（中位 · 摘录）

| | SHAKE-128f | SHAKE-128s | SHA2-128f | SHA2-128s |
|--|----------:|----------:|----------:|----------:|
| KeyGen | **1.41 ms** | **90.3 ms** | 0.83 ms | 53.9 ms |
| Sign | **33.1 ms** | **690 ms** | 19.6 ms | 410 ms |
| Verify | **1.91 ms** | **0.68 ms** | 1.18 ms | 0.40 ms |

## 结论

1. NPU 单核 ON 相对本 CPU 基准约慢 **10×–16×**。
2. **V2@N35 vs 仅 `-O3` CPU**：KeyGen 多数仍 V2 更快；**Sign/Verify 多数参数上 CPU 更快**（V2 为 ΣTD）。
3. 取向：V2 对本树 NPU 单核成立；要对齐本 CPU 基准，Sign/Verify 仍需减 launch / 提高片内并行。

## SHAKE（µs · 中位 · 可引用）

| 参数·算子 | liboqs | NPU ON | NPU V2@N35 | CPU÷V2 |
|-----------|-------:|-------:|-----------:|-------:|
| 128f KeyGen | 1415 | 14518 | **746** | 1.90× |
| 128f Sign | 33149 | 351798 | 84341 | 0.39× |
| 128f Verify | 1908 | 22254 | 3604 | 0.53× |
| 128s KeyGen | 90316 | 929509 | **45788** | 1.97× |
| 128s Sign | 689776 | 7233129 | 990635 | 0.70× |
| 128s Verify | 680 | 7850 | 1765 | 0.39× |
| 192f Sign | 54064 | 647239 | 203338 | 0.27× |
| 256f Sign | 112727 | 1364817 | 364119 | 0.31× |

## SHA2（µs · 中位 · 摘录 · 可引用）

| 参数·算子 | liboqs | NPU ON | NPU V2@N35 | CPU÷V2 |
|-----------|-------:|-------:|-----------:|-------:|
| 128f KeyGen | 826 | 12987 | **788** | 1.05× |
| 128f Sign | 19585 | 318189 | 71159 | 0.28× |
| 128f Verify | 1180 | 19227 | 3709 | 0.32× |
| 128s Sign | 410086 | 6624172 | 877379 | 0.47× |

全 36 格见 `liboqs_pure_o3_only_vs_npu_stable.md`。

---

## 非基准说明（勿当主口径外发）

| 实验 | 用途 | 外发？ |
|------|------|--------|
| `-O3` + `-mno-avx* -mno-aes -mno-sha` | 敏感度；与仅 `-O3` 同量级 | **否**（多余夹紧，非主口径） |
| `-O3 -march=native` | 本机开 AVX 自动向量化后约 SHAKE **1.26×**；AES-NI 仍不参与 SLH | **否**（绑具体 CPU） |
| 卡顿首轮 / 未 QC 草稿 | — | **已删** |
