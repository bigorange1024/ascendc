# FIPS205 SLH · T_io + T_pipe full matrix
- stamp: f205_tpipe_full_20261029T040054Z tip=3352dbdc
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0 N_ON=1 N_SHARD=35 ROUNDS=3
- T_pipe: 首段编排→设备就绪（含中途调度；不含构图/最终 D2H）

## Counts
- PASS metric rows: 324
- FAIL rows: 0
- expect: 324 (36×3×3 if full defaults)
- RESULT_DIR: /mnt/workspace/user_data/f205_tpipe_full_20261029T040054Z
