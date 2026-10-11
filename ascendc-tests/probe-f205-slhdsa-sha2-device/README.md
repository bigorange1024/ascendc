# probe-f205-slhdsa-sha2-device

FIPS 205 **SLH-DSA-SHA2** 六参数 AscendC 实验（非交付）。

| 环境变量 | 取值 |
|----------|------|
| `SLH_PARAM` | `128s` `128f` `192s` `192f` `256s` `256f` |
| `SLH_MODE` | `keygen` `wots` `sign` `verify` |

哈希：`library/shared/sha2_kernel/`（ADRSc、state_seeded；192/256 的 H/T/Hmsg/PRFmsg 走 SHA-512）。Golden：liboqs `slh_sha2.c`。

```bash
SLH_PARAM=128f SLH_MODE=wots bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=192s SLH_MODE=keygen bash run.sh -r cpu -v Ascend910B4
# SIM：建议先 wots；全量 keygen/sign 很重
SLH_PARAM=128f SLH_MODE=wots KERNEL_COMPUTE_BUDGET_SEC=3600 bash run.sh -r sim -v Ascend910B4
```

与 SHAKE 版差异见 `library/shared/sha2_kernel/INDEX.md`。  
矩阵脚本：`scripts/run_six_param_cpu_matrix.sh` · `scripts/run_six_param_sim_wots.sh`。  
验收状态：`STATUS.md` · qa：`qa/2026-10/2026-10-11-SLH-DSA-SHA2六参数用例矩阵.md`。
