# 2026-09-14 · Ops12 NPU：编一次×30 + Σ Task Duration

## 目标

12 算子（Alg.13–18 × cann-ntt / aiv-ntt）真机验收：

1. **编一次跑 30 次**（`SKIP_BUILD=1` `RUN_ROUNDS=30`）正确性 + 防挂死  
2. **性能主口径 = Σ Task Duration**（lean msprof `op_summary`），**不用** host `wall_sec`

驱动：`scripts/cannlab/ops12_npu30_taskdur.sh`  
stamp：`ops12_npu30_20260914T061321Z`  
产物：[`qa/artifacts/ops12-npu30-20260914T061321Z/`](../artifacts/ops12-npu30-20260914T061321Z/)

## 结论（硬）

| 项 | 结果 |
|----|------|
| 正确性 | **12/12 PASS**（每算子 30/30） |
| 卡死 | **hang=0** |
| 性能口径 | **e2e_compute_us = Σ Task Duration（µs）** |
| 平台 | Ascend910B3；`ASCEND_DEVICE_ID=0`；Host launch=1 |

## 图（按路线 / PKE·KEM 分组）

> 排序：**先路线**（cann-ntt → aiv-ntt），同路线内 **PKE（Alg.13–15）** 一组、**KEM（Alg.16–18）** 一组，组内按算法编号。不用实验目录暗号作主标签。

![按路线分组的 Σ Task Duration](../artifacts/ops12-npu30-20260914T061321Z/ops12-npu30-by-route-task-duration.png)

## 表 · cann-ntt

| 组别 | 算子 | Σ Task Duration (µs) | rounds |
|------|------|---------------------:|--------|
| PKE | Alg.13 PKE KeyGen | **579.480** | 30/30 |
| PKE | Alg.14 Encrypt | **577.320** | 30/30 |
| PKE | Alg.15 Decrypt | **455.100** | 30/30 |
| KEM | Alg.16 KEM KeyGen | **683.480** | 30/30 |
| KEM | Alg.17 Encaps | **605.540** | 30/30 |
| KEM | Alg.18 Decaps | **1095.380** | 30/30 |

## 表 · aiv-ntt

| 组别 | 算子 | Σ Task Duration (µs) | rounds |
|------|------|---------------------:|--------|
| PKE | Alg.13 PKE KeyGen | **782.560** | 30/30 |
| PKE | Alg.14 Encrypt | **1198.180** | 30/30 |
| PKE | Alg.15 Decrypt | **320.340** | 30/30 |
| KEM | Alg.16 KEM KeyGen | **840.940** | 30/30 |
| KEM | Alg.17 Encaps | **1252.860** | 30/30 |
| KEM | Alg.18 Decaps | **1626.320** | 30/30 |

## 同算子双路线对照

| 组别 | 算子 | cann-ntt (µs) | aiv-ntt (µs) | aiv/cann |
|------|------|-------------:|-------------:|---------:|
| PKE | Alg.13 PKE KeyGen | 579.480 | 782.560 | 1.35× |
| PKE | Alg.14 Encrypt | 577.320 | 1198.180 | **2.08×** |
| PKE | Alg.15 Decrypt | 455.100 | 320.340 | 0.70× |
| KEM | Alg.16 KEM KeyGen | 683.480 | 840.940 | 1.23× |
| KEM | Alg.17 Encaps | 605.540 | 1252.860 | **2.07×** |
| KEM | Alg.18 Decaps | 1095.380 | 1626.320 | 1.48× |

完整 md：[`by-route-REPORT.md`](../artifacts/ops12-npu30-20260914T061321Z/by-route-REPORT.md)

## 解读：为何 cann 上 KEM KeyGen>Encaps，aiv 上相反

观测：

- cann：KEM KeyGen **683.5** > Encaps **605.5**  
- aiv：Encaps **1252.9** ≫ KEM KeyGen **840.9**

结构关系（实测增量）：

| 关系 | cann | aiv |
|------|-----:|----:|
| Encaps − Encrypt | +28 µs | +55 µs |
| KEM KeyGen − PKE KeyGen | +104 µs | +58 µs |
| Encrypt − PKE KeyGen | ≈0 | **+416 µs** |

解释（非测量异常）：

1. **Encaps ≈ Encrypt + FO**；**KEM KeyGen ≈ PKE KeyGen + H(ek)/拼 dk**。  
2. **KeyGen 路径**停在 NTT 域（SampleNTT + NTT + matvec → `t̂`），基本不做 INTT。  
3. **Encrypt/Encaps 路径**额外需要 **INTT + Compress/ByteEncode**。  
4. **cann-ntt** 上 KeyGen≈Encrypt（~580 µs），KEM 尾部比 FO 更重 → KeyGen_KEM > Encaps。  
5. **aiv-ntt（纯向量）** 上 Encrypt 族相对 KeyGen 明显更贵（~2×）→ Encaps 继承该成本 → Encaps ≫ KeyGen_KEM。

后续若要量化，应对 fused 核做分段计时（SampleNTT / NTT / matvec / INTT / compress / hash-tail）。

## 文档 / 图谱刷新指针

- NPU 一览：[`qa/active_metrics_summary.md`](../active_metrics_summary.md) §B  
- KB：[`Encrypt-cann-ntt-kb.md`](../../docs/notes/Encrypt-cann-ntt-kb.md) · [`Encrypt-aiv-vector-kb.md`](../../docs/notes/Encrypt-aiv-vector-kb.md)  
- 手册：[`graph-tests/OPS12-RUNBOOK.md`](../../graph-tests/OPS12-RUNBOOK.md)  
- 图谱：`docs/rg-encrypt-cann-ntt.yaml` · `docs/rg-encrypt-aiv-vector.yaml` · `docs/rg-ascendc-engineering.yaml`
