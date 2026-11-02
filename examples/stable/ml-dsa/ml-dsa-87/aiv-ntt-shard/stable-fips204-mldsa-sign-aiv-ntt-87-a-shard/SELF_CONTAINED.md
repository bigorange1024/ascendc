# SELF_CONTAINED — stable-fips204-mldsa-sign-aiv-ntt-87-a-shard
- AscendC / Host / scripts / `vendor/aiv_ntt` 均在本目录。
- 允许外部：`library/shared/`、仓库 `scripts/`、ACVP golden。
- **禁止**编译期依赖探针路径；`MULTI_INST` 仅入口+Host。
