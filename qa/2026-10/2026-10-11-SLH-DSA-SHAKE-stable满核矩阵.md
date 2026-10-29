# 2026-10-11 — SLH-DSA-SHAKE stable AIV 单核+满核矩阵

关键字：**stable** · **SHAKE-128f/s** · KeyGen/Sign/Verify · `MULTI_INST=1/40` · ΣTD · η≈1 · stamp `slhdsa_aiv_fullchip_20261011T061544Z` · **12/12**

## 范围

| 项 | 值 |
|----|-----|
| 树 | `examples/stable/slh-dsa/shake/.../stable-fips205-slhdsa-*-aiv-*` |
| 主机 | HiDevLab `hidevlab-npu` · Ascend910B4 · `ASCEND_DEVICE_ID=0` |
| 脚本 | `scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh` |
| 语义 | `blockDim=N`；每 AIV 1 份完整用例（非单签名跨核分片） |
| 口径 | ΣTD µs；N=1 → op/s=`1e6/ΣTD`；N>1 → `N/(ΣTD×1e-6)`；η=`T1/TN`；**禁 host wall** |
| 前置修复 | meta@32 + `WriteMetaSlot32`（见 [MULTI_INST-meta32](2026-10-11-SLH-DSA-SHAKE-MULTI_INST-meta32.md)） |

## 结果（pass=12 fail=0）

| param | op | N=1 ΣTD (µs) | N=40 ΣTD (µs) | η | 满核 op/s |
|-------|----|-------------:|--------------:|--:|----------:|
| 128f | keygen | 14004.100 | 14021.120 | 0.9988 | 2853 |
| 128f | sign | 315555.785 | 315653.847 | 0.9997 | 127 |
| 128f | verify | 17868.057 | 19556.811 | 0.9136 | 2045 |
| 128s | keygen | 895535.913 | 895552.634 | 1.0000 | 45 |
| 128s | sign | 6568920.027 | 6569247.213 | 1.0000 | 6 |
| 128s | verify | 6336.766 | 6909.118 | 0.9172 | 5789 |

原始 TSV：[`artifacts-slhdsa-aiv-fullchip-results.tsv`](artifacts-slhdsa-aiv-fullchip-results.tsv) · 仓内副本 [`../../artifacts/2026-10-11-slhdsa-aiv-fullchip/results.tsv`](../../artifacts/2026-10-11-slhdsa-aiv-fullchip/results.tsv)。

读数：KeyGen/Sign η≈**1.0**（真并行）；Verify η≈**0.91–0.92**（仍可接受）。128s Sign 单核 ~6.6 s，满核吞吐低属参数本身（高树）。进正式表见 [`../pqc_operators_perf_910B3.md`](../pqc_operators_perf_910B3.md) §7。

## 复现

```bash
bash scripts/hidevlab/agent_connect.sh --probe
bash scripts/hidevlab/sync_paths.sh examples/stable/slh-dsa scripts/hidevlab \
  library/shared/shake_xof_kernel library/shared/keccak_f1600_kernel
bash scripts/hidevlab/agent_connect.sh --exec '
  source /usr/local/Ascend/cann/set_env.sh
  export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:$LD_LIBRARY_PATH
  export ASCEND_DEVICE_ID=0 ASCENDC_CASE_SUPPORTS_NPU=1
  cd /workspace/ascendc && bash scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh
'
```
