# PQC 算子性能一览（精简）

**刷新**：2026-10-20（补 **表 C** 指针：V2 多核单用例延迟 + liboqs 粗对比；表 A/B 仍 2026-10-11/19）  
**范围**：**ML-KEM（含 PKE）**、**ML-DSA**、**SLH-DSA-SHAKE/SHA2** 的 **`examples/stable/`** 顶层算子；§7/§8 **表 B** = stable `BATCH_INST` 全参数矩阵（stamp `…T030135Z`）。KEM/DSA：AIV NTT / Cube NTT；SLH：AIV-only（六参数 × KeyGen/Sign/Verify）。  
**不含**：积木 / 玩具 / 图测历史 / host `wall_sec`。HashF Bridge 探针已迁出主表，见实验当日日志 [`2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md`](2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md)。  
**本文件为现行唯一性能表**（端到端 + KEM/DSA）。旧全量台账已归档：[`../docs/history/notes/qa-active-metrics-summary-2026-10.md`](../docs/history/notes/qa-active-metrics-summary-2026-10.md)（不再维护）。

**怎么读数**

| 指标 | 含义 |
|------|------|
| 模拟器时钟周期 | CAModel `Total tick`，只用于软件模拟对比，**不能**当成真机微秒 |
| 真机任务耗时 | lean msprof Σ Task Duration，单位 µs |
| **单核单用例** | `MULTI_INST=1`，每核跑 1 份完整作业（端到端 1 次算子） |
| **满核每核单用例** | `MULTI_INST=40`，**每 AIV 各** 1 份完整单用例 |
| **单核 Batch（E2E）** | `MULTI_INST=1`，`BATCH_INST=K`（核内连续 K 份完整 KeyGen/Sign/Verify） |
| 单核吞吐（ops/s） | 单用例：`1/(ΣTD×10⁻⁶)`；E2E Batch：`(N×K)/(ΣTD×10⁻⁶)`，取整 |
| 满核吞吐（ops/s） | `N / (ΣTD × 10⁻⁶)`，取整 |
| 并行效率 η | 单核耗时 ÷ 满核耗时（越接近 1 越好） |
| 吞吐比 K8/K1 | E2E 表 B：`(K=8 ops/s) / (K=1 ops/s)`；>1 表示跨槽批有收益 |
| 满核实例数 | AIV **40** 路；Cube **20** 路。**禁止横比**两路线满核 ops/s |
| host `[wall_sec]` | 整机墙钟，**禁止**填性能栏 |

**SLH 表怎么拆（三张，勿混）**

| 表 | 语义 | 开关 |
|----|------|------|
| **表 A · 单用例（V1 多实例）** | 每核各跑完整用例；左单核 / 右满核 | `MULTI_INST=N`，默认无 shard |
| **表 B · Batch（V1 吞吐）** | 同核连续 K 份完整算子 | `BATCH_INST=K` |
| **表 C · 多核单用例（V2 延迟）** | **一份**用例跨核分片；禁 SyncAll | `SLH_*_SHARD=1` · `MULTI_INST=N` · 单槽 |

端到端 §7/§8：表 A = stable 满核单用例（2026-10-11）；表 B = stable `BATCH_INST`（2026-10-19 msprof；Sign **无**满核 Batch；KG/Ver 满核 lean 见复测日志）。合入说明 [`2026-10/2026-10-19-SLH-DSA-stable合入BATCH_INST.md`](2026-10/2026-10-19-SLH-DSA-stable合入BATCH_INST.md) · NPU 复测 [`2026-10/2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md`](2026-10/2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md)。HashF 探针 `batch=35` **≠** E2E `BATCH_INST`，见 [`2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md`](2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md)。

**表 C（V2）已落 stable 树**（同 `examples/stable/slh-dsa/{shake,sha2}/…` KeyGen/Sign/Verify，默认 flag=0；非另立算子包）。NPU ΣTD 全矩阵：[`2026-10/2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`](2026-10/2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md) · [`2026-10/2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md`](2026-10/2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md)。与 **liboqs 单线程 C ref** 对照（**唯一**）：[`2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md`](2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md) — CPU 基准 **仅** `gcc -O3 -std=c11`（不加任何 `-m*`）· 3 轮中位 · QC_PASS · **墙钟/ΣTD + cycles + ops/s**（云端 2.4 GHz；估 i7-13700K 5.4 GHz / EPYC 7313P 3.7 GHz；NPU=`10⁶/ΣTD`）。

**章节地图（与 KEM 同构）**

| 节 | 内容 |
|----|------|
| §1 | ML-KEM · 模拟器时钟周期 |
| §2 | ML-DSA · 模拟器时钟周期 |
| §3 | ML-KEM · 真机单实例 |
| §4 | ML-KEM · 真机满核 |
| §5 | ML-DSA · 真机单实例 |
| §6 | ML-DSA · 真机满核 |
| §7 | SLH-DSA-SHAKE · 表 A 单用例 + **表 B `BATCH_INST`**（表 C 见节首指针） |
| §8 | SLH-DSA-SHA2 · 表 A 单用例 + **表 B `BATCH_INST`**（表 C 见节首指针） |

---

## 1. ML-KEM · 模拟器时钟周期（stable · 512/768/1024 · 双路线）

> 来源：2026-09-17/18 stable 验收。路径 `examples/stable/ml-kem/ml-kem-{512,768,1024}/{aiv,cube}-ntt/`。

| 参数组 | 算子 | AIV 路线（周期） | Cube 路线（周期） |
|--------|------|----------------:|------------------:|
| 512 | PKE KeyGen | 411975 | 363332 |
| 512 | PKE Encrypt | 783578 | 421316 |
| 512 | PKE Decrypt | 283358 | 360644 |
| 512 | KEM KeyGen | 472196 | 468060 |
| 512 | KEM Encaps | 826091 | 464733 |
| 512 | KEM Decaps | 1149546 | 844224 |
| 768 | PKE KeyGen | 760640 | 627911 |
| 768 | PKE Encrypt | 1255829 | 657113 |
| 768 | PKE Decrypt | 362726 | 493935 |
| 768 | KEM KeyGen | 845670 | 769136 |
| 768 | KEM Encaps | 1332183 | 725559 |
| 768 | KEM Decaps | 1737885 | 1236087 |
| 1024 | PKE KeyGen | 1275936 | 1025785 |
| 1024 | PKE Encrypt | 1885255 | 1004762 |
| 1024 | PKE Decrypt | 456824 | 624690 |
| 1024 | KEM KeyGen | 1358182 | 1207416 |
| 1024 | KEM Encaps | 1977641 | 1070149 |
| 1024 | KEM Decaps | 2511451 | 1746413 |

---

## 2. ML-DSA · 模拟器时钟周期（stable · 44/65/87 · 双路线）

> 路径 `examples/stable/ml-dsa/ml-dsa-{44,65,87}/{aiv,cube}-ntt/`。每次 1 用例、1 launch。差值 = Cube − AIV。

| 参数组 | 算子 | AIV 路线（周期） | Cube 路线（周期） | 差值（周期） | 相对变化 |
|--------|------|----------------:|------------------:|-------------:|---------:|
| 44 | KeyGen | 1577075 | 1891996 | +314921 | +20.0% |
| 44 | Sign | 6732003 | 7472430 | +740427 | +11.0% |
| 44 | Verify accept | 2102017 | 2107661 | +5644 | +0.3% |
| 44 | Verify reject | 2320635 | 2329200 | +8565 | +0.4% |
| 65 | KeyGen | 2761251 | 3046128 | +284877 | +10.3% |
| 65 | Sign | 4465110 | 4181115 | −283995 | −6.4% |
| 65 | Verify accept | 3433926 | 2894607 | −539319 | −15.7% |
| 65 | Verify reject | 3123639 | 2527874 | −595765 | −19.1% |
| 87 | KeyGen | 4406339 | 4797697 | +391358 | +8.9% |
| 87 | Sign | 6550017 | 5019356 | −1530661 | −23.4% |
| 87 | Verify accept | 5061929 | 3547194 | −1514735 | −29.9% |
| 87 | Verify reject | 4981324 | 3485506 | −1495818 | −30.0% |

---

## 3. ML-KEM · 真机单实例耗时与吞吐（stable · 2026-09-21）

> 平台 Ascend910B3；每次只跑 **1** 个实例。耗时单位微秒；吞吐 = 1e6 ÷ 耗时（ops/s，取整）。

| 参数组 | 算子 | AIV 耗时（µs） | Cube 耗时（µs） | AIV 吞吐（ops/s） | Cube 吞吐（ops/s） |
|--------|------|---------------:|----------------:|------------------:|-------------------:|
| 512 | PKE KeyGen | 246.620 | 207.080 | 4055 | 4829 |
| 512 | PKE Encrypt | 481.820 | 257.640 | 2075 | 3881 |
| 512 | PKE Decrypt | 194.760 | 259.980 | 5135 | 3846 |
| 512 | KEM KeyGen | 276.040 | 263.460 | 3623 | 3796 |
| 512 | KEM Encaps | 500.180 | 274.480 | 1999 | 3643 |
| 512 | KEM Decaps | 721.560 | 545.420 | 1386 | 1833 |
| 768 | PKE KeyGen | 464.440 | 359.800 | 2153 | 2779 |
| 768 | PKE Encrypt | 792.540 | 392.320 | 1262 | 2549 |
| 768 | PKE Decrypt | 251.280 | 354.340 | 3980 | 2822 |
| 768 | KEM KeyGen | 502.560 | 438.860 | 1990 | 2279 |
| 768 | KEM Encaps | 821.440 | 420.600 | 1217 | 2378 |
| 768 | KEM Decaps | 1113.220 | 785.460 | 898 | 1273 |
| 1024 | PKE KeyGen | 778.880 | 584.980 | 1284 | 1709 |
| 1024 | PKE Encrypt | 1205.000 | 569.360 | 830 | 1756 |
| 1024 | PKE Decrypt | 320.100 | 455.960 | 3124 | 2193 |
| 1024 | KEM KeyGen | 841.760 | 684.500 | 1188 | 1461 |
| 1024 | KEM Encaps | 1242.340 | 607.860 | 805 | 1645 |
| 1024 | KEM Decaps | 1611.800 | 1085.820 | 620 | 921 |

---

## 4. ML-KEM · 真机满核多实例（KeyGen / Encaps / Decaps · 2026-09-29）

> 每个 AI Core / AIV 上跑 **1 份完整算子**；AIV 满核 **40** 路，Cube 满核 **20** 路。  
> 「单实例耗时」与「满核耗时」来自同一次满核矩阵；并行效率 = 单实例耗时 ÷ 满核耗时。  
> 原始表：[`artifacts/2026-09-29-full-npu/kem_fullchip_combined_ops_int.tsv`](artifacts/2026-09-29-full-npu/kem_fullchip_combined_ops_int.tsv)。

| 参数组 | 算子 | 路线 | 同时实例数 | 单实例耗时（µs） | 满核耗时（µs） | 并行效率 | 满核吞吐（ops/s） |
|--------|------|------|----------:|-----------------:|---------------:|---------:|------------------:|
| 512 | KeyGen | AIV | 40 | 272.500 | 281.700 | 0.9673 | 141995 |
| 512 | KeyGen | Cube | 20 | 257.440 | 288.760 | 0.8915 | 69262 |
| 512 | Encaps | AIV | 40 | 500.480 | 510.820 | 0.9798 | 78305 |
| 512 | Encaps | Cube | 20 | 272.740 | 319.660 | 0.8532 | 62566 |
| 512 | Decaps | AIV | 40 | 720.900 | 729.800 | 0.9878 | 54810 |
| 512 | Decaps | Cube | 20 | 541.080 | 600.500 | 0.9010 | 33306 |
| 768 | KeyGen | AIV | 40 | 501.640 | 513.720 | 0.9765 | 77863 |
| 768 | KeyGen | Cube | 20 | 432.400 | 466.940 | 0.9260 | 42832 |
| 768 | Encaps | AIV | 40 | 820.680 | 833.640 | 0.9845 | 47982 |
| 768 | Encaps | Cube | 20 | 416.000 | 453.480 | 0.9174 | 44103 |
| 768 | Decaps | AIV | 40 | 1109.900 | 1118.040 | 0.9927 | 35777 |
| 768 | Decaps | Cube | 20 | 767.380 | 837.660 | 0.9161 | 23876 |
| 1024 | KeyGen | AIV | 40 | 840.260 | 850.300 | 0.9882 | 47042 |
| 1024 | KeyGen | Cube | 20 | 677.780 | 706.560 | 0.9593 | 28306 |
| 1024 | Encaps | AIV | 40 | 1229.200 | 1240.880 | 0.9906 | 32235 |
| 1024 | Encaps | Cube | 20 | 615.400 | 652.600 | 0.9430 | 30647 |
| 1024 | Decaps | AIV | 40 | 1615.300 | 1626.180 | 0.9933 | 24598 |
| 1024 | Decaps | Cube | 20 | 1062.940 | 1123.540 | 0.9461 | 17801 |

读数：并行效率大约在 **0.85–0.99**（Cube、小参数组更低，例如 512 Encaps Cube 为 0.8532）；说明满核是真并行，不是把 N 路串行叠起来。

---

## 5. ML-DSA · 真机单实例耗时与吞吐（stable · 2026-10-08）

> 路径 `examples/stable/ml-dsa/ml-dsa-{44,65,87}/{aiv,cube}-ntt/`。平台 Ascend910B3；每次 **1** 实例（Cube N=1 为 bat16 单例路径）。  
> 耗时 = lean ΣTD（µs）；吞吐 = 1e6 ÷ 耗时。满核见 **§6**。  
> AIV 采自 `mldsa_aiv_fullchip_20261007T115345Z` 的 N=1；Cube 采自 `mldsa_stable_cube_fullchip_20261008T005836Z` 的 N=1。

| 参数组 | 算子 | AIV 耗时（µs） | Cube 耗时（µs） | AIV 吞吐（ops/s） | Cube 吞吐（ops/s） |
|--------|------|---------------:|----------------:|------------------:|-------------------:|
| 44 | KeyGen | 775.835 | 877.220 | 1289 | 1140 |
| 44 | Sign | 3144.043 | 2855.440 | 318 | 350 |
| 44 | Verify | 970.499 | 834.120 | 1030 | 1199 |
| 65 | KeyGen | 1331.406 | 1430.040 | 751 | 699 |
| 65 | Sign | 2095.522 | 1650.660 | 477 | 606 |
| 65 | Verify | 1578.491 | 1207.720 | 634 | 828 |
| 87 | KeyGen | 2134.062 | 2226.940 | 469 | 449 |
| 87 | Sign | 3118.822 | 2319.120 | 321 | 431 |
| 87 | Verify | 2413.048 | 1438.420 | 414 | 695 |

读数：单核耗时约 **0.78–3.14 ms**；吞吐约 **318–1289 (AIV)** / **350–1199 (Cube)** ops/s。Cube 在 Sign/Verify 多数更快；KeyGen 略慢于 AIV。

---

## 6. ML-DSA · 真机满核多实例（KeyGen / Sign / Verify · stable · 2026-10-08）

> 每个 AI Core / AIV 上跑 **1 份完整算子**；AIV 满核 **40** 路，Cube 满核 **20** 路。  
> 并行效率 = 单实例耗时 ÷ 满核耗时。**禁止**横比 AIV/Cube 满核 ops/s（核数不同）。**禁** host wall。  
> AIV：`scripts/hidevlab/mldsa_aiv_fullchip_taskdur.sh` · [`artifacts/2026-10-07-mldsa-aiv-fullchip/results_merged.tsv`](artifacts/2026-10-07-mldsa-aiv-fullchip/results_merged.tsv)。  
> Cube：`scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh` · [`artifacts/2026-10-08-mldsa-stable-cube-fullchip/results.tsv`](artifacts/2026-10-08-mldsa-stable-cube-fullchip/results.tsv) · `pass=18 fail=0`。

| 参数组 | 算子 | 路线 | 同时实例数 | 单实例耗时（µs） | 满核耗时（µs） | 并行效率 | 满核吞吐（ops/s） |
|--------|------|------|----------:|-----------------:|---------------:|---------:|------------------:|
| 44 | KeyGen | AIV | 40 | 775.835 | 785.416 | 0.9878 | 50928 |
| 44 | KeyGen | Cube | 20 | 877.220 | 944.180 | 0.9291 | 21182 |
| 44 | Sign | AIV | 40 | 3144.043 | 3159.943 | 0.9950 | 12658 |
| 44 | Sign | Cube | 20 | 2855.440 | 3447.380 | 0.8283 | 5802 |
| 44 | Verify | AIV | 40 | 970.499 | 983.680 | 0.9866 | 40664 |
| 44 | Verify | Cube | 20 | 834.120 | 909.540 | 0.9171 | 21989 |
| 65 | KeyGen | AIV | 40 | 1331.406 | 1344.747 | 0.9901 | 29745 |
| 65 | KeyGen | Cube | 20 | 1430.040 | 1502.600 | 0.9517 | 13310 |
| 65 | Sign | AIV | 40 | 2095.522 | 2112.842 | 0.9918 | 18932 |
| 65 | Sign | Cube | 20 | 1650.660 | 1861.120 | 0.8869 | 10746 |
| 65 | Verify | AIV | 40 | 1578.491 | 1589.832 | 0.9929 | 25160 |
| 65 | Verify | Cube | 20 | 1207.720 | 1297.000 | 0.9312 | 15420 |
| 87 | KeyGen | AIV | 40 | 2134.062 | 2147.103 | 0.9939 | 18630 |
| 87 | KeyGen | Cube | 20 | 2226.940 | 2293.620 | 0.9709 | 8720 |
| 87 | Sign | AIV | 40 | 3118.822 | 3136.623 | 0.9943 | 12753 |
| 87 | Sign | Cube | 20 | 2319.120 | 2602.120 | 0.8912 | 7686 |
| 87 | Verify | AIV | 40 | 2413.048 | 2425.589 | 0.9948 | 16491 |
| 87 | Verify | Cube | 20 | 1438.420 | 1552.360 | 0.9266 | 12884 |

读数：AIV η≈**0.99**、满核吞吐约 **1.3万–5.1万** ops/s；Cube η≈**0.83–0.97**、满核吞吐约 **0.58万–2.2万** ops/s（Sign 略低：拒采环 + SyncAll）。正确性均为 PASS（AIV Sign PackSig / Cube PackSig·KeyGenPack·WriteOk 均已本地+DataCopy）。

## 7. SLH-DSA-SHAKE · 表 A 单用例 + 表 B `BATCH_INST`（六参数 E2E · AIV）

### 表 A · 单核单用例 + 满核每核单用例（stable · 2026-10-11）

> **表 A（单用例）**：左=单核单用例（`MULTI_INST=1`），右=满核每核单用例（`MULTI_INST=40`，每 AIV 1 份完整算子）。  
> 脚本：`HASH=shake … scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh` · stamp `slhdsa_shake_aiv_fullchip_20261011T082616Z` · **pass=36 fail=0**。  
> 原始表：[`2026-10/artifacts-slhdsa-shake-aiv-fullchip-six-results.tsv`](2026-10/artifacts-slhdsa-shake-aiv-fullchip-six-results.tsv)。  
> 前置：meta@32 `WriteMetaSlot32`；CPU MI∈{1,2} 36×2 + NPU MI=1 18/18。

| 参数组 | 算子 | 路线 | 单核单用例（µs） | 单核吞吐（ops/s） | 满核每核单用例（µs） | 并行效率 η | 满核吞吐（ops/s） |
|--------|------|------|-----------------:|------------------:|---------------------:|----------:|------------------:|
| shake-128s | KeyGen | AIV | 1189652.809 | 1 | 1189678.350 | 1.0000 | 34 |
| shake-128s | Sign | AIV | 8914231.987 | 0 | 8914421.910 | 1.0000 | 4 |
| shake-128s | Verify | AIV | 9346.847 | 107 | 10199.284 | 0.9164 | 3922 |
| shake-128f | KeyGen | AIV | 18597.832 | 54 | 18610.991 | 0.9993 | 2149 |
| shake-128f | Sign | AIV | 431104.013 | 2 | 431172.635 | 0.9998 | 93 |
| shake-128f | Verify | AIV | 26646.972 | 38 | 29196.644 | 0.9127 | 1370 |
| shake-192s | KeyGen | AIV | 1843998.923 | 1 | 1845457.492 | 0.9992 | 22 |
| shake-192s | Sign | AIV | 16410179.636 | 0 | 16407734.447 | 1.0001 | 2 |
| shake-192s | Verify | AIV | 14179.063 | 71 | 15420.588 | 0.9195 | 2594 |
| shake-192f | KeyGen | AIV | 28827.056 | 35 | 28843.956 | 0.9994 | 1387 |
| shake-192f | Sign | AIV | 739032.706 | 1 | 739309.271 | 0.9996 | 54 |
| shake-192f | Verify | AIV | 42722.294 | 23 | 43622.292 | 0.9794 | 917 |
| shake-256s | KeyGen | AIV | 1279794.390 | 1 | 1280744.629 | 0.9993 | 31 |
| shake-256s | Sign | AIV | 15142897.195 | 0 | 15140686.051 | 1.0001 | 3 |
| shake-256s | Verify | AIV | 22226.504 | 45 | 23320.486 | 0.9531 | 1715 |
| shake-256f | KeyGen | AIV | 80003.499 | 12 | 80017.179 | 0.9998 | 500 |
| shake-256f | Sign | AIV | 1594027.289 | 1 | 1594200.812 | 0.9999 | 25 |
| shake-256f | Verify | AIV | 45089.041 | 22 | 47467.548 | 0.9499 | 843 |

读数：KeyGen/Sign η≈**1.0**；Verify η≈**0.91–0.98**。s 档 Sign 单核数秒～十余秒（高树）。

### 表 B · 单核 `BATCH_INST` K=1 vs K=8（stable · 2026-10-19）

> **表 B（E2E Batch）**：同核连续 K 份完整算子；ΣTD = **msprof** `Task Duration` 加总（µs）；吞吐 = `(N×K)/(ΣTD×10⁻⁶)`。  
> 树：`examples/stable/slh-dsa/shake/…` · 口径：SHAKE-128\* 跨槽 Hash 批；192/256 核内串行槽。  
> 脚本：`TREE=stable bash scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh` · stamp `slhdsa_batch_allparams_stable_20261019T030135Z` · CANNLab 910B3 · **108/108 PASS**。  
> Sign **不做**满核 Batch；KG/Ver 满核每核单用例仍见 **表 A**（另有 lean `N=40 K=1` 见复测日志）。  
> 原始：[`2026-10/artifacts-slhdsa-batch-inst-stable-20261019-lean-k1k8.tsv`](2026-10/artifacts-slhdsa-batch-inst-stable-20261019-lean-k1k8.tsv) · 链结果 [`…-results.tsv`](2026-10/artifacts-slhdsa-batch-inst-stable-20261019-results.tsv) · 日志 [`2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md`](2026-10/2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md)。  
> 前版 incubating 同口径对照：`slhdsa_batch_allparams_retest_20261015T005622Z`。

| 参数组 | 算子 | 路线 | 单核 K=1（µs） | K=1 吞吐（ops/s） | 单核 Batch K=8（µs） | K=8 吞吐（ops/s） | 吞吐比 K8/K1 |
|--------|------|------|---------------:|------------------:|---------------------:|------------------:|-------------:|
| shake-128s | KeyGen | AIV | 1102080.400 | 1 | 7139137.920 | 1 | 1.24× |
| shake-128s | Sign | AIV | 8537122.560 | 0 | 55381947.880 | 0 | 1.23× |
| shake-128s | Verify | AIV | 7847.880 | 127 | 55444.600 | 144 | 1.13× |
| shake-128f | KeyGen | AIV | 17228.300 | 58 | 111567.440 | 72 | 1.24× |
| shake-128f | Sign | AIV | 407213.700 | 2 | 2662594.400 | 3 | 1.22× |
| shake-128f | Verify | AIV | 22273.800 | 45 | 158567.500 | 50 | 1.12× |
| shake-192s | KeyGen | AIV | 1699965.240 | 1 | 13764570.740 | 1 | 0.99× |
| shake-192s | Sign | AIV | 15415362.880 | 0 | 123949798.420 | 0 | 1.00× |
| shake-192s | Verify | AIV | 11908.500 | 84 | 98559.480 | 81 | 0.97× |
| shake-192f | KeyGen | AIV | 26570.880 | 38 | 215078.200 | 37 | 0.99× |
| shake-192f | Sign | AIV | 689953.180 | 1 | 5550053.960 | 1 | 0.99× |
| shake-192f | Verify | AIV | 35777.220 | 28 | 283285.760 | 28 | 1.01× |
| shake-256s | KeyGen | AIV | 1184653.860 | 1 | 9534233.580 | 1 | 0.99× |
| shake-256s | Sign | AIV | 14118832.440 | 0 | 113046105.400 | 0 | 1.00× |
| shake-256s | Verify | AIV | 18802.420 | 53 | 149597.080 | 53 | 1.01× |
| shake-256f | KeyGen | AIV | 74049.400 | 14 | 595904.020 | 13 | 0.99× |
| shake-256f | Sign | AIV | 1499154.220 | 1 | 11996823.340 | 1 | 1.00× |
| shake-256f | Verify | AIV | 38040.940 | 26 | 299780.400 | 27 | 1.02× |

读数：SHAKE-**128\*** 跨槽批吞吐比约 **1.12–1.24×**；192/256（串行槽）≈**1.0×**。HashF 探针台账见 [`2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md`](2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md)（`batch=35` ≠ 本表 `BATCH_INST`）。

### 表 C · V2 多核单用例延迟（stable · 2026-10-20 · 指针）

> 同一 stable SHAKE 树 · `SLH_SIGN_AUTH_SHARD` / `SLH_KEYGEN_LEAF_SHARD` / `SLH_VERIFY_WOTS_SHARD` · @N35 ΣTD。  
> 全矩阵与相对 ON 的 Δ：[`2026-10/2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`](2026-10/2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md)。  
> vs liboqs 单线程 ref：[`2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md`](2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md)。

## 8. SLH-DSA-SHA2 · 表 A 单用例 + 表 B `BATCH_INST`（六参数 E2E · AIV）

### 表 A · 单核单用例 + 满核每核单用例（stable · 2026-10-11）

> **表 A（单用例）**：左=单核单用例（`MULTI_INST=1`），右=满核每核单用例（`MULTI_INST=40`）。  
> 脚本：`HASH=sha2 … scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh` · stamp `slhdsa_sha2_aiv_fullchip_20261011T091211Z` · **pass=36 fail=0**。  
> 原始表：[`2026-10/artifacts-slhdsa-sha2-aiv-fullchip-six-results.tsv`](2026-10/artifacts-slhdsa-sha2-aiv-fullchip-six-results.tsv)。  
> 哈希：`library/shared/sha2_kernel` 默认标量 HashF；meta@32。CPU MI∈{1,2} 36×2 + NPU MI=1 18/18。

| 参数组 | 算子 | 路线 | 单核单用例（µs） | 单核吞吐（ops/s） | 满核每核单用例（µs） | 并行效率 η | 满核吞吐（ops/s） |
|--------|------|------|-----------------:|------------------:|---------------------:|----------:|------------------:|
| sha2-128s | KeyGen | AIV | 907392.789 | 1 | 907344.329 | 1.0001 | 44 |
| sha2-128s | Sign | AIV | 7083310.564 | 0 | 7084072.240 | 0.9999 | 6 |
| sha2-128s | Verify | AIV | 6886.238 | 145 | 7797.095 | 0.8832 | 5130 |
| sha2-128f | KeyGen | AIV | 14193.523 | 70 | 14205.404 | 0.9992 | 2816 |
| sha2-128f | Sign | AIV | 340650.626 | 3 | 340815.669 | 0.9995 | 117 |
| sha2-128f | Verify | AIV | 20812.355 | 48 | 21619.132 | 0.9627 | 1850 |
| sha2-192s | KeyGen | AIV | 1359526.303 | 1 | 1359630.386 | 0.9999 | 29 |
| sha2-192s | Sign | AIV | 12694864.503 | 0 | 12695696.960 | 0.9999 | 3 |
| sha2-192s | Verify | AIV | 10789.916 | 93 | 11378.228 | 0.9483 | 3515 |
| sha2-192f | KeyGen | AIV | 21262.784 | 47 | 21288.345 | 0.9988 | 1879 |
| sha2-192f | Sign | AIV | 567783.544 | 2 | 568077.791 | 0.9995 | 70 |
| sha2-192f | Verify | AIV | 31070.761 | 32 | 32199.124 | 0.9650 | 1242 |
| sha2-256s | KeyGen | AIV | 924202.265 | 1 | 924295.528 | 0.9999 | 43 |
| sha2-256s | Sign | AIV | 11432955.131 | 0 | 11433520.562 | 1.0000 | 3 |
| sha2-256s | Verify | AIV | 16291.385 | 61 | 17341.506 | 0.9394 | 2307 |
| sha2-256f | KeyGen | AIV | 57783.915 | 17 | 57804.135 | 0.9997 | 692 |
| sha2-256f | Sign | AIV | 1197719.910 | 1 | 1198037.877 | 0.9997 | 33 |
| sha2-256f | Verify | AIV | 32506.130 | 31 | 34297.345 | 0.9478 | 1166 |

读数：KeyGen/Sign η≈**1.0**；Verify η≈**0.88–0.97**。s 档 Sign 最重。

### 表 B · 单核 `BATCH_INST` K=1 vs K=8（stable · 2026-10-19）

> **表 B（E2E Batch）**：SHA2 阶段 0 为核内**串行槽**（K 份完整用例顺序执行），预期吞吐比≈**1.0×**；ΣTD = **msprof** Task Duration。  
> 树：`examples/stable/slh-dsa/sha2/…` · 同链 stamp `slhdsa_batch_allparams_stable_20261019T030135Z` · **108/108 PASS**。  
> Sign **不做**满核 Batch；KG/Ver 满核见表 A。  
> 原始：[`2026-10/artifacts-slhdsa-batch-inst-stable-20261019-lean-k1k8.tsv`](2026-10/artifacts-slhdsa-batch-inst-stable-20261019-lean-k1k8.tsv) · 日志 [`2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md`](2026-10/2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md)。

| 参数组 | 算子 | 路线 | 单核 K=1（µs） | K=1 吞吐（ops/s） | 单核 Batch K=8（µs） | K=8 吞吐（ops/s） | 吞吐比 K8/K1 |
|--------|------|------|---------------:|------------------:|---------------------:|------------------:|-------------:|
| sha2-128s | KeyGen | AIV | 830339.560 | 1 | 6642319.620 | 1 | 1.00× |
| sha2-128s | Sign | AIV | 6625349.460 | 0 | 53001524.420 | 0 | 1.00× |
| sha2-128s | Verify | AIV | 6356.240 | 157 | 53608.700 | 149 | 0.95× |
| sha2-128f | KeyGen | AIV | 12986.500 | 77 | 103851.980 | 77 | 1.00× |
| sha2-128f | Sign | AIV | 318188.960 | 3 | 2545216.020 | 3 | 1.00× |
| sha2-128f | Verify | AIV | 19228.140 | 52 | 152451.620 | 52 | 1.01× |
| sha2-192s | KeyGen | AIV | 1243274.420 | 1 | 9946304.240 | 1 | 1.00× |
| sha2-192s | Sign | AIV | 11827632.760 | 0 | 94608035.920 | 0 | 1.00× |
| sha2-192s | Verify | AIV | 9936.080 | 101 | 78337.140 | 102 | 1.01× |
| sha2-192f | KeyGen | AIV | 19445.420 | 51 | 155510.800 | 51 | 1.00× |
| sha2-192f | Sign | AIV | 529428.340 | 2 | 4233637.740 | 2 | 1.00× |
| sha2-192f | Verify | AIV | 28688.960 | 35 | 228420.680 | 35 | 1.00× |
| sha2-256s | KeyGen | AIV | 842950.980 | 1 | 6743564.340 | 1 | 1.00× |
| sha2-256s | Sign | AIV | 10590610.580 | 0 | 84725964.580 | 0 | 1.00× |
| sha2-256s | Verify | AIV | 14996.200 | 67 | 119891.340 | 67 | 1.00× |
| sha2-256f | KeyGen | AIV | 52707.100 | 19 | 421596.960 | 19 | 1.00× |
| sha2-256f | Sign | AIV | 1114766.560 | 1 | 8920260.400 | 1 | 1.00× |
| sha2-256f | Verify | AIV | 29970.780 | 33 | 237852.160 | 34 | 1.01× |

读数：SHA2 表 B 吞吐比≈**1.0×**（串行槽，符合阶段 0）；与 SHAKE-128\* 跨槽批 **分列**对照。HashF 探针台账见 [`2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md`](2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md)。

### 表 C · V2 多核单用例延迟（stable · 2026-10-20 · 指针）

> 同一 stable SHA2 树 · 同协议 V2 flag · @N35 ΣTD。  
> 全矩阵：[`2026-10/2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md`](2026-10/2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md)。  
> vs liboqs：[`2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md`](2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md)。

