# SELF_CONTAINED — Sign 44

- 自包含：`include/` + `vendor/aiv_ntt`；不编译依赖探针路径  
- `MULTI_INST` / `RUN_ITERS` 仅 Host + entry；业务核 `SignInternal` 不改  
