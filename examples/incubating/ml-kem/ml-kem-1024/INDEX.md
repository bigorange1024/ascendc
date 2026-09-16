# examples/incubating/ml-kem/ml-kem-1024 — ML-KEM-1024 预研（exp-*）

**参数组**：FIPS 203 **ML-KEM-1024**（k=4）。  
**上级**：[../INDEX.md](../INDEX.md) · [../../INDEX.md](../../INDEX.md)  
**探针**：[`ascendc-tests/ml-kem/ml-kem-1024/`](../../../../ascendc-tests/ml-kem/ml-kem-1024/)（本轮 **未**动）  
**定型空壳**：[`examples/stable/ml-kem/ml-kem-1024/`](../../../stable/ml-kem/ml-kem-1024/)

**2026-09-16 处置**：

| 原 exp | 去向 |
|--------|------|
| PKE / KEM **KeyGen** | [`../../../history/history-exp-fips203-mlkem-*-keygen-k4/`](../../../history/INDEX.md) |
| Encrypt / Decrypt / Encaps / Decaps(+ct) | [`../../../frozen/frozen-exp-mlkem-1024-enc-decaps/`](../../../frozen/frozen-exp-mlkem-1024-enc-decaps/FROZEN.md) |
| `exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4` | [`../../../frozen/frozen-exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/`](../../../frozen/frozen-exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/FROZEN.md)（不再使用） |
| `exp-sepolyvec8-ntt-k8` | [`../../../history/history-exp-sepolyvec8-ntt-k8/`](../../../history/history-exp-sepolyvec8-ntt-k8/HISTORY.md)（已过时） |

**前缀**：`exp-<简述>/`。研究代码**只写此处（本参数组下）**。

---

## 当前仍留在 incubating 的积木

| 目录 | 方案简述 | 状态 |
|------|----------|------|
| [exp-fips203-mlkem-pke-stage1-encode-vec/](exp-fips203-mlkem-pke-stage1-encode-vec/) | F203 Stage1 纯向量 encode | `aiv=1/2/8` 对拍 |
| [exp-fips203-mlkem-pke-stage3-routea-mod-vec/](exp-fips203-mlkem-pke-stage3-routea-mod-vec/) | F203 Stage3 RouteA+mod 向量预研 | `aiv=1/2/8` 对拍 |
| [exp-fips203-compress-unified-int-vec-k4/](exp-fips203-compress-unified-int-vec-k4/) | 统一整数 Compress_d | **CPU ✓ / SIM ✓** |
| [exp-fips203-decompress-unified-int-vec-k4/](exp-fips203-decompress-unified-int-vec-k4/) | 统一整数 Decompress_d | **CPU ✓ / SIM 部分** |

NTT 主路径与交付：[`graph-tests/`](../../../../graph-tests/INDEX.md) Ops12 FIXED。  
**块紧凑 S0 已否决** → [`frozen-exp-mlkem-sepolyvec8-ntt-k4-block`](../../../frozen/frozen-exp-mlkem-sepolyvec8-ntt-k4-block/)。

---

## 维护

新增 `exp-*` → 增加一行。关闭路线 → `history/` 或 `frozen/`。
