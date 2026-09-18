# stable Ops12 KEM roundtrip NPU（liboqs fixture → AscendC）
- stamp: stable_ops12_512_768_kem_rt_20260918T165136Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0 CANNLAB=1
- policy: SKIP_CPU=1 SKIP_SIM=1 NPU_TRIALS=1；每 trial：kg→ep→dp accept→dp reject
- git: 766ea37 cursor/kem-2launch-sticky-1534

| route | status | trials | wall_s |
|-------|--------|-------:|-------:|
| 768-cube | **PASS** | 1 | 122 |
| 768-aiv | **PASS** | 1 | 15 |
| 512-cube | **PASS** | 1 | 16 |
| 512-aiv | **PASS** | 1 | 16 |

## 结论
- pass=4 fail=0 hang=0（routes=4）
- 产物：`/mnt/workspace/stable_ops12_512_768_kem_rt_20260918T165136Z`
