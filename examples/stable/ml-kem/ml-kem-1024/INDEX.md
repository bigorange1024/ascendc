# examples/stable/ml-kem/ml-kem-1024 — ML-KEM-1024 定型（stable-*）

**参数组**：FIPS 203 **ML-KEM-1024**（k=4）。  
**上级**：[../INDEX.md](../INDEX.md) · [../../INDEX.md](../../INDEX.md)  
**状态（2026-09-16）**：**本目录已无活跃 `stable-*` 算子**。

| 原算子 | 去向 |
|--------|------|
| PKE / KEM **KeyGen** | [`../../../history/`](../../../history/INDEX.md)（闲置；无已知卡死） |
| Encrypt / Decrypt / Encaps / Decaps(+ct) | [`../../../frozen/frozen-stable-mlkem-1024-enc-decaps/`](../../../frozen/frozen-stable-mlkem-1024-enc-decaps/FROZEN.md)（卡死根因未找到 → 不可用） |

**当前交付入口（examples 外）**：[`graph-tests/`](../../../../graph-tests/INDEX.md) Ops12 FIXED。  
**预研残留积木**：[`../../../incubating/ml-kem/ml-kem-1024/`](../../../incubating/ml-kem/ml-kem-1024/)

---

## 维护

新晋级须用户 `#交付#`，并新建 `stable-*` 目录；**禁止**从本轮 frozen 包抄码。
