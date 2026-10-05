# vendor/cube_ntt — 来源与切断

| 项 | 值 |
|----|-----|
| 来源 | `ascendc-tests/probe-f204-cube-keygen-device-44/vendor/cube_ntt/`（2026-10-05 一次性） |
| LUT 脚本伴生 | `scripts/gen_pqc_data.py` ← `probe-f204-cube-intt-author/scripts/gen_pqc_data.py` |
| 之后 | **禁止**编译期 `#include` / CMake `add_subdirectory` / Python `sys.path` 回探针 |

引擎契约：`KERNEL_TYPE_MIX_AIC_1_2` · CrossCore modeId=2 · SyncAll 在 Wait 环外 · DCCI 相位墙 · pad16 tile · DSA 4-digit（非 Kyber 2-digit）。
