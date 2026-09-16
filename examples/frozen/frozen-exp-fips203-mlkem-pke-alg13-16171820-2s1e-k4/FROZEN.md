# ⛔ 已冻结（2026-09-16）

**原路径**：`examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/`  
**冻结类型**：**不再使用**（旧 2s1e 行 16–20 预研；非当前交付入口）

## 冻结原因

| 类别 | 说明 |
|------|------|
| **路线退役** | Alg.13 行 16–20 的 2s1e MIX+UB 预研壳；用户判决 **不再使用** |
| **非卡死否决** | 曾 CPU/SIM 绿；本冻结是 **停用**，不是「根因未明的卡死包」；亦勿当活跃模板 |

## 禁令

- **禁止**作活跃 `exp-*` / 新 stable 实现模板。  
- **禁止**抄本目录核编排进 graph-tests FIXED 或新 examples。  
- **允许**：只读 `FROZEN.md` / STATUS / customspec。

## 继任（examples 外）

[`graph-tests/kg_cann_ntt/`](../../../graph-tests/kg_cann_ntt/)（KeyGen 1-launch）· 探针对照 [`ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-2s1e-alg13-16171820-vec-k4-v2/`](../../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-2s1e-alg13-16171820-vec-k4-v2/)（探针树本轮未迁）
