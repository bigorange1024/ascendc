# probe-stable-ops-950 fail-fast matrix
- stamp: 20261106T033900Z
- mode: dsa-shard9
- SOC=Ascend950PR_9599 RUN_MODE=npu FAIL_FAST=1
- DSA_SHARD_N=16
- cases: 9
- gates: cross-launch-gm + shard-env assert（见 GATE_950.md）

- PASS `dsa-keygen-aiv-shard-44`
- PASS `dsa-sign-aiv-shard-44`
- PASS `dsa-verify-aiv-shard-44`
- PASS `dsa-keygen-aiv-shard-65`
- PASS `dsa-sign-aiv-shard-65`
- PASS `dsa-verify-aiv-shard-65`
- PASS `dsa-keygen-aiv-shard-87`
- PASS `dsa-sign-aiv-shard-87`
- PASS `dsa-verify-aiv-shard-87`

## Result
- PASS: 9/9
- FAIL_FAST did not trigger
