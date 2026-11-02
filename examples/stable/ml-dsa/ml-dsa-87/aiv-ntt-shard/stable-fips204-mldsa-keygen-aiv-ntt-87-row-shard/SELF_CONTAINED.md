# SELF_CONTAINED — stable-fips204-mldsa-keygen-aiv-ntt-87-row-shard
- AscendC / Host / scripts / vendor 均在本目录。
- 允许外部：`library/shared/`（Keccak）、仓库 `scripts/*.sh` CANN 壳、ACVP（thirdparty liboqs 向量，golden 用）。
- **禁止**编译期 `#include` `ascendc-tests/` / `frozen/` / 其它 `examples/*/`。
- 来源：一次性 vendor 自 `probe-f204-aiv-ntt-keygen-device`，已切断外链；`MULTI_INST` 仅入口+Host。
