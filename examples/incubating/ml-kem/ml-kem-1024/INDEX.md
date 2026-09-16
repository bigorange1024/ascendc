# examples/incubating/ml-kem/ml-kem-1024 — ML-KEM-1024 预研（exp-*）

**参数组**：FIPS 203 **ML-KEM-1024**（k=4）。  
**上级**：[../INDEX.md](../INDEX.md) · [../../INDEX.md](../../INDEX.md)  
**探针**：[`ascendc-tests/history/ml-kem/ml-kem-1024/`](../../../../ascendc-tests/history/ml-kem/ml-kem-1024/)（已闲置）  
**定型空壳**：[`examples/stable/ml-kem/ml-kem-1024/`](../../../stable/ml-kem/ml-kem-1024/)

六算子 / 2s1e / sepolyvec8 已迁 history·frozen（见上级 INDEX）。

---

## 当前实验

| 目录 | 方案简述 | 状态 |
|------|----------|------|
| [exp-fips203-mlkem-ntt-cann-mix-k4/](exp-fips203-mlkem-ntt-cann-mix-k4/) | **正向 NTT · cann-ntt**（MIX AIC₁AIV₂ · Cube `AicMmad`）；[customspec](exp-fips203-mlkem-ntt-cann-mix-k4/exp-fips203-mlkem-ntt-cann-mix-k4-实现方案-customspec.pdf) | **CPU ✓ / SIM ✓** tick **11032**（bench=4）；自包含 · [STATUS](exp-fips203-mlkem-ntt-cann-mix-k4/STATUS.md) |
| [exp-fips203-mlkem-ntt-aiv-only-k4/](exp-fips203-mlkem-ntt-aiv-only-k4/) | **正向 NTT · aiv-ntt**（纯 AIV · Gather 蝶形）；[customspec](exp-fips203-mlkem-ntt-aiv-only-k4/exp-fips203-mlkem-ntt-aiv-only-k4-实现方案-customspec.pdf) | **CPU ✓ / SIM ✓** tick **7820**（单 poly）；自包含 · [STATUS](exp-fips203-mlkem-ntt-aiv-only-k4/STATUS.md) |
| [exp-fips203-mlkem-pke-stage1-encode-vec/](exp-fips203-mlkem-pke-stage1-encode-vec/) | F203 Stage1 纯向量 encode | `aiv=1/2/8` 对拍 |
| [exp-fips203-mlkem-pke-stage3-routea-mod-vec/](exp-fips203-mlkem-pke-stage3-routea-mod-vec/) | F203 Stage3 RouteA+mod | `aiv=1/2/8` 对拍 |
| [exp-fips203-compress-unified-int-vec-k4/](exp-fips203-compress-unified-int-vec-k4/) | 统一整数 Compress_d | **CPU ✓ / SIM ✓** |
| [exp-fips203-decompress-unified-int-vec-k4/](exp-fips203-decompress-unified-int-vec-k4/) | 统一整数 Decompress_d | **CPU ✓ / SIM 部分** |

**交付入口（全链）**：[`graph-tests/`](../../../../graph-tests/INDEX.md) Ops12 FIXED。

---

## 维护

新增 `exp-*` → 先有 `*-customspec.*`，再写码；结束一轮更新 STATUS + 本表。
