# 2026-10-21 · liboqs 单线程 C ref vs NPU stable V2

关键字：**liboqs** · **slh_dsa_c** · **`-O3` 无 AES-NI / 无 AVX** · 3 轮中位 · Ascend910B3 ΣTD

## 口径（唯一可引用）

| 侧 | 定义 |
|----|------|
| **CPU** | `thirdparty/liboqs/.../slh_dsa_c` 纯 C 直编；`gcc -O3 -std=c11 -march=x86-64 -mtune=generic -mno-avx -mno-avx2 -mno-avx512f -mno-avx512vl -mno-aes -mno-sha`；`taskset -c 0`；墙钟 µs |
| **质控** | 测前清理占核孤儿进程；load1≈0.22 起测；**3 轮取中位数**；36/36 格轮间散差 **&lt;10%**（本轮 QC_PASS） |
| **NPU** | Ascend910B3 · `examples/stable/slh-dsa/{shake,sha2}/…` · msprof **ΣTD** · V2=`SLH_*_SHARD` @N35 |
| 限制 | 跨平台数量级对比（x86 KVM 墙钟 vs NPU ΣTD），非同机头对头 |

**已删除、禁止再引用**：此前所有 liboqs 墙钟草稿（含卡顿 ~2× 慢的首轮、未夹 AES/AVX 的临时稿、VOID 标记文件）。本页数字即现行唯一 CPU 对照。

原始：`liboqs_slh_o3_noaes_noavx_wallbench.txt` · 中位 TSV `liboqs_slh_o3_noaes_noavx_median.tsv` · 对照表 `liboqs_o3_noaes_noavx_vs_npu_stable.md`（agent artifacts）。

NPU 矩阵：[`2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`](2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md) · [`2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md`](2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md)。

## 量级（中位 · 摘录）

| | SHAKE-128f | SHAKE-128s | SHA2-128f | SHA2-128s |
|--|----------:|----------:|----------:|----------:|
| KeyGen | **1.43 ms** | **90.8 ms** | 0.87 ms | 53.5 ms |
| Sign | **33.2 ms** | **692 ms** | 19.6 ms | 412 ms |
| Verify | **1.91 ms** | **0.68 ms** | 1.19 ms | 0.38 ms |

## 结论

1. NPU 单核 ON 相对本 CPU 口径约慢 **10×–16×**；V2 相对 ON 的降幅有一半是在追 CPU。
2. **V2@N35 vs 本 CPU**：KeyGen 多数仍 V2 更快（约 1×–2×；SHA2 部分接近）；**Sign/Verify 多数参数上 CPU 更快**（CPU÷V2 常 &lt;1；V2 为 ΣTD）。
3. 取向不变：V2 对本树 NPU 单核成立；要对齐本 CPU 口径，Sign/Verify 仍需减 launch / 提高片内并行。

## SHAKE（µs · 中位 · 可引用）

| 参数·算子 | liboqs | NPU ON | NPU V2@N35 | CPU÷V2 |
|-----------|-------:|-------:|-----------:|-------:|
| 128f KeyGen | 1433 | 14518 | **746** | 1.92× |
| 128f Sign | 33173 | 351798 | 84341 | 0.39× |
| 128f Verify | 1911 | 22254 | 3604 | 0.53× |
| 128s KeyGen | 90836 | 929509 | **45788** | 1.98× |
| 128s Sign | 692357 | 7233129 | 990635 | 0.70× |
| 128s Verify | 676 | 7850 | 1765 | 0.38× |
| 192f Sign | 54264 | 647239 | 203338 | 0.27× |
| 256f Sign | 112847 | 1364817 | 364119 | 0.31× |

## SHA2（µs · 中位 · 摘录 · 可引用）

| 参数·算子 | liboqs | NPU ON | NPU V2@N35 | CPU÷V2 |
|-----------|-------:|-------:|-----------:|-------:|
| 128f KeyGen | 866 | 12987 | **788** | 1.10× |
| 128f Sign | 19621 | 318189 | 71159 | 0.28× |
| 128f Verify | 1194 | 19227 | 3709 | 0.32× |
| 128s Sign | 412048 | 6624172 | 877379 | 0.47× |

全 36 格见 artifacts 对照表。

---

## 附录 · 打开 AVX / AES-NI 会怎样？（2026-10-21 补测）

### liboqs FIPS205 用不用这些指令？

| | |
|--|--|
| **AES-NI** | **不用。** SLH 只有 SHAKE/SHA2，无 AES 代码路径；`-maes` 打开后二进制仍无 `aesenc`。 |
| **XKCP AVX2 Keccak** | **SLH 不用。** `slh_dsa_c` 自带 portable `keccak_f1600`；库内 AVX2 Keccak 属 `OQS_SHA3`，不接到 SLH。 |
| **编译器 AVX 自动向量化** | **会。** `-O3 -march=native` 后出现大量 `ymm`；相对主口径（`-mno-avx* -mno-aes -mno-sha`）SHAKE 约 **1.26×**，SHA2 约 **1.06×**。 |
| **SHA-NI** | 硬件/编译器可开，但 portable SHA2 C **未发出** `sha256rnds2`。 |

### 同机 3 轮中位 · Sign 摘录

| | 主口径（无 AVX/AES） | `-march=native` | 加速 |
|--|-------------------:|----------------:|-----:|
| SHAKE-128f | 33.2 ms | **26.2 ms** | 1.27× |
| SHAKE-128s | 692 ms | **548 ms** | 1.26× |
| SHA2-128f | 19.6 ms | **18.5 ms** | 1.06× |

相对 NPU V2：native 后 CPU 更强，Sign/Verify 仍多为 CPU 更快；KeyGen 仍常见 V2 略胜（如 SHAKE-128f CPU÷V2≈1.50×）。全表：`liboqs_o3_native_vs_npu_stable.md`。

> **对外主口径仍是上文「无 AES-NI / 无 AVX」表**；本附录仅回答「打开 ISA 后」的敏感度，不替换主表。
