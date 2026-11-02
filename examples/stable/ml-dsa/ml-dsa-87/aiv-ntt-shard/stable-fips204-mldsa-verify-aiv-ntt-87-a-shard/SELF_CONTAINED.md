# SELF_CONTAINED — stable-fips204-mldsa-verify-aiv-ntt-87-a-shard
- AscendC / Host / scripts / `vendor/aiv_ntt`（自 Sign vendor **拷贝**，非探针 symlink）均在本目录。
- 允许外部：`library/shared/`、仓库 `scripts/`、ACVP golden。
- 默认 `VERIFY_EXP=baseline`（E2 UseHint fuse）；`MULTI_INST` 仅入口+Host。
