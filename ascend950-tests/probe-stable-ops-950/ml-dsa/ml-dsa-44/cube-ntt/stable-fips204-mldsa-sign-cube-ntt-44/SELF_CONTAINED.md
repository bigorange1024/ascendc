# SELF_CONTAINED — stable-fips204-mldsa-sign-cube-ntt-44

| 允许 | 禁止 |
|------|------|
| 本目录 `include/` · `vendor/cube_ntt/` · `scripts/` | `ascendc-tests/` 编译/运行依赖 |
| `library/shared/keccak_f1600_kernel` | aiv-ntt / 其它 examples |
| 仓库根 `scripts/*.sh` | 运行时回链 sibling probe |

一次性从 `probe-f204-cube-sign-device-44` vendor；`scripts/gen_pqc_data.py` 同轮纳入。
