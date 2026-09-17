# stable Ops12 KEM roundtrip NPU（liboqs fixture → AscendC）
- stamp: stable_ops12_kem_rt_20260917T082030Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0 CANNLAB=1
- policy: SKIP_CPU=1 SKIP_SIM=1 NPU_TRIALS=1；每 trial：kg→ep→dp accept→dp reject
- git: 766ea37 cursor/kem-2launch-sticky-1534

| route | status | trials | wall_s |
|-------|--------|-------:|-------:|
| cube | **PASS** | 1 | 331 |
| aiv | **PASS** | 1 | 117 |

## 结论
- pass=2 fail=0 hang=0（routes=2）
- 产物：`/mnt/workspace/stable_ops12_kem_rt_20260917T082030Z`
