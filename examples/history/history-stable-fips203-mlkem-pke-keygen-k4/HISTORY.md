# HISTORY — ML-KEM-1024 PKE KeyGen（stable）闲置归档

| 字段 | 内容 |
|------|------|
| **归档日** | 2026-09-16 |
| **原路径** | `examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-keygen-k4/` |
| **性质** | **路线退役 / 闲置**（非否决、非卡死） |

## 为何进 history（不是 frozen）

- CPU / SIM / KAT 曾绿；用户判决：**至少没有运行时卡死**，只是旧 2-launch examples 路线 **不再用作交付入口**。  
- 与 Encrypt/Decrypt/Encaps/Decaps 不同：后者因 **NPU 卡死根因未找到** 进 `frozen/`。

## 禁令

- **勿当**当前交付 / 上机默认入口。  
- **允许**只读对照（布局、customspec、STATUS）。

## 继任

[`graph-tests/kg_cann_ntt/KG16-pke-keygen-1launch`](../../../graph-tests/kg_cann_ntt/) · [`graph-tests/aiv-kem-vector-sim/AK-G-pke-keygen`](../../../graph-tests/aiv-kem-vector-sim/)
