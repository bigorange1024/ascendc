# SELF_CONTAINED — probe-f204-aiv-ntt-author

对齐 [`docs/engineering/用例自包含与设备全链约束.md`](../../docs/engineering/用例自包含与设备全链约束.md)。

| 资产 | 本目录路径 | 上游（仅 provenance） |
|------|------------|----------------------|
| AIV 核 | `single_aiv_mldsa_ntt.cpp` · `include/*` · `generated/*` | `thirdparty/aiv-ntt` ML-DSA 分支 |
| Host | `main.cpp` · `data_utils.h` · `scripts/` · `cmake/` · `run.sh` | 本仓探针壳 |

**禁止**：编译/运行路径依赖 `thirdparty/aiv-ntt` 或 `library/shared`（本探针未用共享原语）。  
仓库 `scripts/*.sh` CANN 壳允许。
