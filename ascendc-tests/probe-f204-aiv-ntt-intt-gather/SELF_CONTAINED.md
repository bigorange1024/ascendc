# SELF_CONTAINED — probe-f204-aiv-ntt-intt-gather

对齐 [`docs/engineering/用例自包含与设备全链约束.md`](../../docs/engineering/用例自包含与设备全链约束.md)。

| 资产 | 本目录路径 | 上游（仅 provenance） |
|------|------------|----------------------|
| AIV 核 / modular | `single_aiv_mldsa_intt.cpp` · `include/modular.hpp` | author Gather+MlDsaFold23 同构拷贝 |
| 表 | `generated/tables.hpp`（`gen_intt_tables.py`） | 正向置换取逆；zetas=pqcrystals |
| Host | `main.cpp` · `scripts/` · `cmake/` · `run.sh` | 本仓探针壳 |

**禁止**：运行时依赖 `thirdparty/`。仓库 `scripts/*.sh` CANN 壳允许。
