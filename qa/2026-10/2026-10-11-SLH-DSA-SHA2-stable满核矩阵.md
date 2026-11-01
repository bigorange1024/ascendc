# 2026-10-11 — SLH-DSA-SHA2 stable AIV 单核+满核矩阵

关键字：**stable** · **SHA2-128f/s** · KeyGen/Sign/Verify · `MULTI_INST=1/40` · ΣTD · η≈1 · stamp `slhdsa_sha2_aiv_fullchip_20261011T070303Z` · **12/12**

## 范围

| 项 | 值 |
|----|-----|
| 树 | `examples/stable/slh-dsa/sha2/.../stable-fips205-slhdsa-*-aiv-*` |
| 主机 | HiDevLab `hidevlab-npu` · Ascend910B4 · `ASCEND_DEVICE_ID=0` |
| 脚本 | `HASH=sha2 scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh` |
| 语义 | `blockDim=N`；每 AIV 1 份完整用例（非单签名跨核分片） |
| 口径 | ΣTD µs；N=1 → op/s=`1e6/ΣTD`；N>1 → `N/(ΣTD×1e-6)`；η=`T1/TN`；**禁 host wall** |
| 哈希 | `library/shared/sha2_kernel`（默认标量 HashF） |
| 前置 | meta@32 + `WriteMetaSlot32`（与 SHAKE 波次 1 同构） |

## 正确性门禁

| 阶 | 结果 |
|----|------|
| CPU `MULTI_INST∈{1,2}` × 6 算子 vs liboqs | **12/12 PASS** |
| NPU `MULTI_INST=1` × 6 算子 vs liboqs | **6/6 PASS** |
| NPU lean 正确性+ΣTD `N∈{1,40}` | **12/12 PASS** |

## 结果（pass=12 fail=0）

| param | op | N=1 ΣTD (µs) | N=40 ΣTD (µs) | η | 满核 op/s |
|-------|----|-------------:|--------------:|--:|----------:|
| 128f | keygen | 14192.364 | 14202.224 | 0.9993 | 2816 |
| 128f | sign | 340646.646 | 340805.250 | 0.9995 | 117 |
| 128f | verify | 20818.476 | 21626.613 | 0.9626 | 1850 |
| 128s | keygen | 907312.428 | 907355.869 | 1.0000 | 44 |
| 128s | sign | 7083658.291 | 7084128.941 | 0.9999 | 6 |
| 128s | verify | 6886.778 | 7792.556 | 0.8838 | 5133 |

原始 TSV：[`artifacts-slhdsa-sha2-aiv-fullchip-results.tsv`](artifacts-slhdsa-sha2-aiv-fullchip-results.tsv) · 仓内副本 [`../../artifacts/2026-10-11-slhdsa-sha2-aiv-fullchip/results.tsv`](../../artifacts/2026-10-11-slhdsa-sha2-aiv-fullchip/results.tsv)。

读数：KeyGen/Sign η≈**1.0**；Verify η≈**0.88–0.96**（与 SHAKE 同量级）。128s Sign 单核 ~7.1 s，满核吞吐低属参数本身。进正式表见 [`../pqc_operators_perf_910B3.md`](../pqc_operators_perf_910B3.md) §8。

## 复现

```bash
bash scripts/hidevlab/agent_connect.sh --probe
bash scripts/hidevlab/sync_paths.sh examples/stable/slh-dsa/sha2 scripts/hidevlab \
  library/shared/sha2_kernel
bash scripts/hidevlab/agent_connect.sh --exec '
  source /usr/local/Ascend/cann/set_env.sh
  export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:$LD_LIBRARY_PATH
  export ASCEND_DEVICE_ID=0 ASCENDC_CASE_SUPPORTS_NPU=1
  cd /workspace/ascendc && HASH=sha2 bash scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh
'
```
