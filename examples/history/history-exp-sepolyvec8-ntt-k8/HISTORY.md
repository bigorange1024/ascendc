# HISTORY — exp-sepolyvec8-ntt-k8 闲置归档

| 字段 | 内容 |
|------|------|
| **归档日** | 2026-09-16 |
| **原路径** | `examples/incubating/ml-kem/ml-kem-1024/exp-sepolyvec8-ntt-k8/` |
| **性质** | **已过时 / 闲置**（非否决、非卡死） |

## 为何进 history（不是 frozen）

- 纯 \(k{=}8\) 批 NTT 回归对照（交错 S0；**非** KeyGen 集成）；CPU/SIM 曾绿。  
- 用户判决：**已过时**，不再当活跃 incubating 入口；可作背景阅读。

## 禁令

- **勿当**当前交付 / 活跃 NTT 入口。  
- **允许**只读对照（PDF / STATUS / 布局）。

## 继任

NTT 主路径与 Ops12 KeyGen：[`graph-tests/kg_cann_ntt/`](../../../graph-tests/kg_cann_ntt/) · [`aiv-kem-vector-sim/`](../../../graph-tests/aiv-kem-vector-sim/)；探针 [`pass-fix-f203-stage123-ntt-intt-polyvec8-vec`](../../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-stage123-ntt-intt-polyvec8-vec/)。  
块紧凑 S0 否决线仍在 [`../frozen/frozen-exp-mlkem-sepolyvec8-ntt-k4-block/`](../../frozen/frozen-exp-mlkem-sepolyvec8-ntt-k4-block/)（**禁止抄**）。
