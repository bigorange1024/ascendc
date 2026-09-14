# 活跃用例 NPU 算子性能一览

| 项 | 内容 |
|----|------|
| **刷新** | **2026-09-14**（Ops12 双路线 1-launch ×12；Σ Task Duration 主口径） |
| **平台** | Ascend910B3 真机；lean msprof `op_summary`（Σ Task Duration） |
| **口径** | 各 kernel **Task Duration** 求和（µs）= 算子端到端设备计算；**禁止**用 host `[wall_sec]` |
| **来源优先级** | 本表 → 各用例 `STATUS.md` → `qa/artifacts/ops12-npu30-*` |
| **范围** | 当前 **FIXED** 12 算子（Alg.13–18 × cann-ntt/aiv-ntt）；旧 RB-* 2-launch 对照见文末附录 |
| **维护** | 上板验收通过后刷新；驱动见 `scripts/cannlab/ops12_npu30_taskdur.sh` |
| **禁止** | 用 host wall / 自造 wall 填本表 |

当日纪要：[2026-09-14-ops12-npu30-task-duration.md](2026-09/2026-09-14-ops12-npu30-task-duration.md)  
产物：[ops12-npu30-20260914T061321Z](artifacts/ops12-npu30-20260914T061321Z/)（含分组图 PNG）

---

## Ops12 · 双路线 1-launch（2026-09-14）★现行

> 模式：`SKIP_BUILD=1` `RUN_ROUNDS=30` + 每算子 1× lean msprof。  
> 正确性：**12/12 PASS**；**hang=0**。Host launch=1。

### cann-ntt

| 组别 | 算子 | 目录 | Σ Task Duration (µs) |
|------|------|------|---------------------:|
| PKE | Alg.13 PKE KeyGen | [`KG16-pke-keygen-1launch`](../graph-tests/kg_cann_ntt/KG16-pke-keygen-1launch/) | **579.480** |
| PKE | Alg.14 Encrypt | [`EN16-encrypt-1launch`](../graph-tests/enc_cann_ntt/EN16-encrypt-1launch/) | **577.320** |
| PKE | Alg.15 Decrypt | [`DN16-decrypt-1launch`](../graph-tests/dec_cann_ntt/DN16-decrypt-1launch/) | **455.100** |
| KEM | Alg.16 KEM KeyGen | [`KK07-kem-keygen-1launch`](../graph-tests/kg_cann_ntt/KK07-kem-keygen-1launch/) | **683.480** |
| KEM | Alg.17 Encaps | [`EP07-encaps-1launch`](../graph-tests/enc_cann_ntt/EP07-encaps-1launch/) | **605.540** |
| KEM | Alg.18 Decaps | [`DP07-decaps-1launch`](../graph-tests/dec_cann_ntt/DP07-decaps-1launch/) | **1095.380** |

### aiv-ntt

| 组别 | 算子 | 目录 | Σ Task Duration (µs) |
|------|------|------|---------------------:|
| PKE | Alg.13 PKE KeyGen | [`AK-G-pke-keygen`](../graph-tests/aiv-kem-vector-sim/AK-G-pke-keygen/) | **782.560** |
| PKE | Alg.14 Encrypt | [`AE-E-encrypt`](../graph-tests/aiv-kem-vector-sim/AE-E-encrypt/) | **1198.180** |
| PKE | Alg.15 Decrypt | [`AD-D-decrypt`](../graph-tests/aiv-kem-vector-sim/AD-D-decrypt/) | **320.340** |
| KEM | Alg.16 KEM KeyGen | [`AK-K-kem-keygen`](../graph-tests/aiv-kem-vector-sim/AK-K-kem-keygen/) | **840.940** |
| KEM | Alg.17 Encaps | [`AE-P-encaps`](../graph-tests/aiv-kem-vector-sim/AE-P-encaps/) | **1252.860** |
| KEM | Alg.18 Decaps | [`AD-P-decaps`](../graph-tests/aiv-kem-vector-sim/AD-P-decaps/) | **1626.320** |

### 读图要点

- **Encaps ≈ Encrypt + FO**；**KEM KeyGen ≈ PKE KeyGen + H(ek)/拼 dk**。  
- cann 上 KeyGen≈Encrypt → **KEM KeyGen > Encaps**；aiv 上 Encrypt≪贵 → **Encaps ≫ KEM KeyGen**（详见当日纪要）。

---

## 附录 · 旧 launch-reduce 重建档（2026-09-10，参考）

> 路径根：[`graph-tests/`](../graph-tests/)。多为 **2-launch REFERENCE**；**非**现行 FIXED 1-launch。

| 实验（角色） | 目录 | NPU Σ Task Duration (µs) | 备注 |
|----|------|--------------------------|------|
| PKE KeyGen · 2 launch | `kg_related/RB-K07-pke-2launch` | 1126.58 | Host 2 |
| KEM KeyGen · 2 launch | `kg_related/RB-K09-kem-2launch` | 1227.12 | Host 2 |
| PKE Encrypt · 对照 | `enc_related/RB-T19-encrypt-ek-decode-full` | 1238.78 | Host 2 |
| KEM Encaps · 对照 | `enc_related/RB-T23-encaps-liboqs-cross` | 1283.54 | Host 2 |
| PKE Decrypt · 1 launch | `dec_related/RB-D09-decrypt-1launch` | 455.74 | Host 1；与现行 DN16 同量级 |
| KEM Decaps · 2 launch | `enc_related/RB-T30-decaps-2launch` | 1719.22 | Host 2 |

### 采集命令（登记前）

```bash
# Ops12 全矩阵（NPU）
bash scripts/cannlab/ops12_npu30_taskdur.sh
# 或远端：RUN_ROUNDS=30 bash /mnt/workspace/ops12_npu30_taskdur.sh
```
