# examples/incubating/ml-kem/ml-kem-1024 — ML-KEM-1024 预研（exp-*）

**参数组**：FIPS 203 **ML-KEM-1024**（k=4）。  
**上级**：[../INDEX.md](../INDEX.md) · [../../INDEX.md](../../INDEX.md)  
**探针**：[`ascendc-tests/history/ml-kem/ml-kem-1024/`](../../../../ascendc-tests/history/ml-kem/ml-kem-1024/)（已闲置）  
**定型空壳**：[`examples/stable/ml-kem/ml-kem-1024/`](../../../stable/ml-kem/ml-kem-1024/)  
**AscendC API**：写码前查 [`library/documents/CANN-AscendC算子开发接口参考-查阅索引.md`](../../../../library/documents/CANN-AscendC算子开发接口参考-查阅索引.md)

自包含约束：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，核/脚本依赖须 vendored 到本 `exp-*` 目录（见 [`用例自包含与设备全链约束.md`](../../../../docs/engineering/用例自包含与设备全链约束.md)）。

---

## Ops12 全链（按路线分目录）

| 路线 | 目录 | 说明 |
|------|------|------|
| **cube-ntt** | [cube-ntt/](cube-ntt/) | Cube / MIX · 6 算子 · [INDEX](cube-ntt/INDEX.md) |
| **aiv-ntt** | [aiv-ntt/](aiv-ntt/) | 纯 AIV · 6 算子 · [INDEX](aiv-ntt/INDEX.md) |

对照交付（graph-tests 原树）：[`graph-tests/`](../../../../graph-tests/INDEX.md) Ops12 FIXED；指标见 [`qa/active_metrics_summary.md`](../../../../qa/active_metrics_summary.md)。

---

## 积木 / 其它实验

| 目录 | 方案简述 | 状态 |
|------|----------|------|
| [exp-fips203-mlkem-ntt-cann-mix-k4/](exp-fips203-mlkem-ntt-cann-mix-k4/) | **正向 NTT · cube-ntt**（MIX AIC₁AIV₂ · Cube `AicMmad`）；[customspec](exp-fips203-mlkem-ntt-cann-mix-k4/exp-fips203-mlkem-ntt-cann-mix-k4-实现方案-customspec.pdf) | **CPU ✓ / SIM ✓** tick **11032**（bench=4）；自包含 · [STATUS](exp-fips203-mlkem-ntt-cann-mix-k4/STATUS.md) |
| [exp-fips203-mlkem-ntt-aiv-only-k4/](exp-fips203-mlkem-ntt-aiv-only-k4/) | **正向 NTT · aiv-ntt**（纯 AIV · Gather 蝶形）；[customspec](exp-fips203-mlkem-ntt-aiv-only-k4/exp-fips203-mlkem-ntt-aiv-only-k4-实现方案-customspec.pdf) | **CPU ✓ / SIM ✓** tick **7820**（单 poly）；自包含 · [STATUS](exp-fips203-mlkem-ntt-aiv-only-k4/STATUS.md) |
| [exp-fips203-mlkem-pke-stage1-encode-vec/](exp-fips203-mlkem-pke-stage1-encode-vec/) | F203 Stage1 纯向量 encode | `aiv=1/2/8` 对拍 |
| [exp-fips203-mlkem-pke-stage3-routea-mod-vec/](exp-fips203-mlkem-pke-stage3-routea-mod-vec/) | F203 Stage3 RouteA+mod | `aiv=1/2/8` 对拍 |
| [exp-fips203-compress-unified-int-vec-k4/](exp-fips203-compress-unified-int-vec-k4/) | 统一整数 Compress_d | **CPU ✓ / SIM ✓** |
| [exp-fips203-decompress-unified-int-vec-k4/](exp-fips203-decompress-unified-int-vec-k4/) | 统一整数 Decompress_d | **CPU ✓ / SIM 部分** |

---

## 维护

新增 Ops12 全链 `exp-*` → 放入对应路线目录 `cube-ntt/` 或 `aiv-ntt/`；先有 `*-customspec.*`，再写码；结束一轮更新 STATUS + 本表与路线 INDEX。
