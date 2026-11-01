# examples/incubating/ml-kem/ml-kem-1024 — ML-KEM-1024 预研（exp-*）

**参数组**：FIPS 203 **ML-KEM-1024**（k=4）。  
**上级**：[../INDEX.md](../INDEX.md) · [../../INDEX.md](../../INDEX.md)  
**探针**：[`ascendc-tests/history/ml-kem/ml-kem-1024/`](../../../../ascendc-tests/history/ml-kem/ml-kem-1024/)（已闲置）  
**定型交付**：[`examples/stable/ml-kem/ml-kem-1024/`](../../../stable/ml-kem/ml-kem-1024/)  
**AscendC API**：写码前查 [`library/documents/CANN-AscendC算子开发接口参考-查阅索引.md`](../../../../library/documents/CANN-AscendC算子开发接口参考-查阅索引.md)

自包含约束：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，核/脚本依赖须 vendored 到本 `exp-*` 目录（见 [`用例自包含与设备全链约束.md`](../../../../docs/engineering/用例自包含与设备全链约束.md)）。

---

## Ops12 全链（按路线分目录）

| 路线 | 目录 | 说明 |
|------|------|------|
| **cube-ntt** | [cube-ntt/](cube-ntt/) | Cube / MIX · 6 算子 · [INDEX](cube-ntt/INDEX.md) |
| **aiv-ntt** | [aiv-ntt/](aiv-ntt/) | 纯 AIV · 6 算子 · [INDEX](aiv-ntt/INDEX.md) |

对照交付：[`examples/stable/ml-kem/ml-kem-1024/`](../../../stable/ml-kem/ml-kem-1024/)；指标见 [`qa/pqc_operators_perf_910B3.md`](../../../../qa/pqc_operators_perf_910B3.md)。

---

## 积木 / 其它实验（已闲置）

下列 6 个残留 `exp-*` 已于 **2026-10-08** 迁入本地 [`examples/history/`](../../../history/INDEX.md)（`history-exp-*`），**不再维护、使用或推送**：

- `history-exp-fips203-mlkem-ntt-cann-mix-k4`
- `history-exp-fips203-mlkem-ntt-aiv-only-k4`
- `history-exp-fips203-mlkem-pke-stage1-encode-vec`
- `history-exp-fips203-mlkem-pke-stage3-routea-mod-vec`
- `history-exp-fips203-compress-unified-int-vec-k4`
- `history-exp-fips203-decompress-unified-int-vec-k4`

本层仅保留 `aiv-ntt/` · `cube-ntt/` Ops12 预研。

---

## 维护

新增 Ops12 全链 `exp-*` → 放入对应路线目录 `cube-ntt/` 或 `aiv-ntt/`；先有 `*-customspec.*`，再写码；结束一轮更新 STATUS + 本表与路线 INDEX。
