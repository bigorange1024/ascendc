# SELF_CONTAINED — stable-fips204-mldsa-keygen-cube-ntt-44

| 允许依赖 | 禁止 |
|----------|------|
| 本目录 `include/` · `vendor/cube_ntt/` · `scripts/` | `#include` / CMake / `sys.path` → `ascendc-tests/` |
| `library/shared/keccak_f1600_kernel`（经 CMake `KECCAK_INC`） | 链 aiv-ntt / 其它 `examples/` / 其它探针 |
| 仓库根 `scripts/{runtime_env,env,sim_env,…}.sh` | 运行时再去 sibling probe 取 LUT 脚本 |

写码来源：探针 `probe-f204-cube-keygen-device-44` **一次性**拷贝后切断外链；LUT 生成器 `scripts/gen_pqc_data.py` 同轮 vendor。
