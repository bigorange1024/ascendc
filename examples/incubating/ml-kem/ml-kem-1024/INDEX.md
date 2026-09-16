# examples/incubating/ml-kem/ml-kem-1024 — ML-KEM-1024 预研（exp-*）

**参数组**：FIPS 203 **ML-KEM-1024**（k=4）。  
**上级**：[../INDEX.md](../INDEX.md) · [../../INDEX.md](../../INDEX.md)  
**探针**：[`ascendc-tests/history/ml-kem/ml-kem-1024/`](../../../../ascendc-tests/history/ml-kem/ml-kem-1024/)（已闲置）  
**定型空壳**：[`examples/stable/ml-kem/ml-kem-1024/`](../../../stable/ml-kem/ml-kem-1024/)  
**AscendC API**：写码前查 [`library/documents/CANN-AscendC算子开发接口参考-查阅索引.md`](../../../../library/documents/CANN-AscendC算子开发接口参考-查阅索引.md)

自包含约束：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，核/脚本依赖须 vendored 到本 `exp-*` 目录（见 [`用例自包含与设备全链约束.md`](../../../../docs/engineering/用例自包含与设备全链约束.md)）。

---

## Ops12 全链（6×2 · cann-ntt / aiv-ntt）

自 `graph-tests/` Ops12 FIXED 迁入的独立 incubating 用例（customspec-first；目录内完整副本）。

| 算子 | cann-ntt | aiv-ntt |
|------|----------|---------|
| Alg.13 PKE KeyGen | [exp-fips203-mlkem-pke-keygen-cann-ntt-k4](exp-fips203-mlkem-pke-keygen-cann-ntt-k4/) | [exp-fips203-mlkem-pke-keygen-aiv-ntt-k4](exp-fips203-mlkem-pke-keygen-aiv-ntt-k4/) |
| Alg.14 Encrypt | [exp-fips203-mlkem-pke-encrypt-cann-ntt-k4](exp-fips203-mlkem-pke-encrypt-cann-ntt-k4/) | [exp-fips203-mlkem-pke-encrypt-aiv-ntt-k4](exp-fips203-mlkem-pke-encrypt-aiv-ntt-k4/) |
| Alg.15 Decrypt | [exp-fips203-mlkem-pke-decrypt-cann-ntt-k4](exp-fips203-mlkem-pke-decrypt-cann-ntt-k4/) | [exp-fips203-mlkem-pke-decrypt-aiv-ntt-k4](exp-fips203-mlkem-pke-decrypt-aiv-ntt-k4/) |
| Alg.16 KEM KeyGen | [exp-fips203-mlkem-kem-keygen-cann-ntt-k4](exp-fips203-mlkem-kem-keygen-cann-ntt-k4/) | [exp-fips203-mlkem-kem-keygen-aiv-ntt-k4](exp-fips203-mlkem-kem-keygen-aiv-ntt-k4/) |
| Alg.17 Encaps | [exp-fips203-mlkem-kem-encaps-cann-ntt-k4](exp-fips203-mlkem-kem-encaps-cann-ntt-k4/) | [exp-fips203-mlkem-kem-encaps-aiv-ntt-k4](exp-fips203-mlkem-kem-encaps-aiv-ntt-k4/) |
| Alg.18 Decaps | [exp-fips203-mlkem-kem-decaps-cann-ntt-k4](exp-fips203-mlkem-kem-decaps-cann-ntt-k4/) | [exp-fips203-mlkem-kem-decaps-aiv-ntt-k4](exp-fips203-mlkem-kem-decaps-aiv-ntt-k4/) |

每例：`*-实现方案-customspec.pdf` · `STATUS.md` · `bash run.sh -r cpu|sim -v Ascend910B4`。

---

## 积木 / 其它实验

| 目录 | 方案简述 | 状态 |
|------|----------|------|
| [exp-fips203-mlkem-ntt-cann-mix-k4/](exp-fips203-mlkem-ntt-cann-mix-k4/) | **正向 NTT · cann-ntt**（MIX AIC₁AIV₂ · Cube `AicMmad`）；[customspec](exp-fips203-mlkem-ntt-cann-mix-k4/exp-fips203-mlkem-ntt-cann-mix-k4-实现方案-customspec.pdf) | **CPU ✓ / SIM ✓** tick **11032**（bench=4）；自包含 · [STATUS](exp-fips203-mlkem-ntt-cann-mix-k4/STATUS.md) |
| [exp-fips203-mlkem-ntt-aiv-only-k4/](exp-fips203-mlkem-ntt-aiv-only-k4/) | **正向 NTT · aiv-ntt**（纯 AIV · Gather 蝶形）；[customspec](exp-fips203-mlkem-ntt-aiv-only-k4/exp-fips203-mlkem-ntt-aiv-only-k4-实现方案-customspec.pdf) | **CPU ✓ / SIM ✓** tick **7820**（单 poly）；自包含 · [STATUS](exp-fips203-mlkem-ntt-aiv-only-k4/STATUS.md) |
| [exp-fips203-mlkem-pke-stage1-encode-vec/](exp-fips203-mlkem-pke-stage1-encode-vec/) | F203 Stage1 纯向量 encode | `aiv=1/2/8` 对拍 |
| [exp-fips203-mlkem-pke-stage3-routea-mod-vec/](exp-fips203-mlkem-pke-stage3-routea-mod-vec/) | F203 Stage3 RouteA+mod | `aiv=1/2/8` 对拍 |
| [exp-fips203-compress-unified-int-vec-k4/](exp-fips203-compress-unified-int-vec-k4/) | 统一整数 Compress_d | **CPU ✓ / SIM ✓** |
| [exp-fips203-decompress-unified-int-vec-k4/](exp-fips203-decompress-unified-int-vec-k4/) | 统一整数 Decompress_d | **CPU ✓ / SIM 部分** |

**对照交付（graph-tests 原树）**：[`graph-tests/`](../../../../graph-tests/INDEX.md) Ops12 FIXED（指标见 [`qa/active_metrics_summary.md`](../../../../qa/active_metrics_summary.md)）。

---

## 维护

新增 `exp-*` → 先有 `*-customspec.*`，再写码；结束一轮更新 STATUS + 本表。
