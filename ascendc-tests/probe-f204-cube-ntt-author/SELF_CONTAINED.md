# SELF_CONTAINED — probe-f204-cube-ntt-author

对齐 [`docs/engineering/用例自包含与设备全链约束.md`](../../docs/engineering/用例自包含与设备全链约束.md)。

| 资产 | 本目录路径 | 上游（仅 provenance，不进编译/运行路径） |
|------|------------|------------------------------------------|
| Cube/MIX 核 | `op_kernel/*` | `thirdparty/cann-ntt/ntt/op_kernel/` |
| 数据生成 | `scripts/gen_pqc_data.py` | `…/ntt_data/gen_pqc_data.py`（本探针只跑 `mldsa-poly/ntt`） |
| 对拍 | `scripts/compare_pqc_data.py` | 同上 compare |
| Host harness | `main.cpp` · `data_utils.h` · `cmake/` · `run.sh` | 本仓 AscendC 探针壳 |

**禁止**：`sys.path` / `#include` 指向 `thirdparty/cann-ntt` 或其它探针。  
仓库 `scripts/{env,sim_env,kernel-run-timeout,camodel_sim_log}.sh` 仅作 CANN 壳（允许）。
