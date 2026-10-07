# PQC 算子性能一览（精简）

**刷新**：2026-10-07  
**范围**：仅 **ML-KEM（含 PKE）** 与 **ML-DSA** 顶层算子；两条实现路线：AIV NTT（aiv-ntt）、Cube NTT（cube-ntt）。  
**不含**：积木用例、玩具用例、图测历史对照、哈希实现新旧对照、已晋级旁证。  
**本文件为现行唯一性能表**。旧全量台账已归档：[`../docs/history/notes/qa-active-metrics-summary-2026-10.md`](../docs/history/notes/qa-active-metrics-summary-2026-10.md)（不再维护）。

**怎么读数**

| 指标 | 含义 |
|------|------|
| 模拟器时钟周期 | CAModel 报的 `Total tick`，只用于软件模拟对比，**不能**当成真机微秒 |
| 真机任务耗时 | lean msprof 对各 kernel 的 Task Duration 求和，单位微秒（µs） |
| 吞吐（ops/s） | 同时跑的实例数 ÷（真机任务耗时 × 10⁻⁶），取整 |
| 并行效率 | 单实例真机任务耗时 ÷ 满核真机任务耗时；越接近 1 越好（理想并行时墙时间几乎不随实例数变长） |
| 满核实例数 | AIV 路线一次最多 **40** 路；Cube 路线一次最多 **20** 路。两路线核数不同，**不要直接比满核吞吐绝对值** |
| host `[wall_sec]` | 整机二进制墙钟（含启动/拷贝），**不是** lean ΣTD；**禁止**填性能栏 |
| ML-DSA 真机 | 正确性 18/18 PASS（Cube `507057` 已修）；单实例 lean §6；AIV 满核 §5；**Cube 满核 §5.1**（**incubating** stamp `mldsa_inc_cube_fullchip_20261007T161352Z` · 18/18；探针旁证同日） |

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

## 2. ML-DSA · 模拟器时钟周期（44/65/87 · AIV vs Cube）

> AIV：2026-09-30 探针验收；Cube：`examples/incubating/.../cube-ntt/` incubating 交付验收（2026-10-05/06）。差值 = Cube − AIV。每次只跑 1 个用例、1 次 launch。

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

## 5. ML-DSA · 真机满核多实例（AIV · 44/65/87 · 2026-10-07）

> 交付树：`examples/stable/ml-dsa/ml-dsa-{44,65,87}/aiv-ntt/stable-…`。  
> 每个 AIV 跑 1 份完整算子；满核 **40** 路；`blockDim=N`、1 launch。  
> 主口径：lean Σ Task Duration（µs）；吞吐 = `N / (ΣTD×10⁻⁶)`；并行效率 η = T(1)/T(40)。**禁** host wall。  
> 采集：`scripts/hidevlab/mldsa_aiv_fullchip_taskdur.sh` · stamp `mldsa_aiv_fullchip_20261007T115345Z`（Sign-44/65 N=40 lean 初采曾跳过正确性）。  
> 原始表：[`artifacts/2026-10-07-mldsa-aiv-fullchip/results_merged.tsv`](artifacts/2026-10-07-mldsa-aiv-fullchip/results_merged.tsv)。  
> **Sign 满核正确性**：初测 Sign-44/65 N≥4 golden FAIL（`PackSig` 标量 `__gm__ uint8` 丢字节）→ 本地拼装 + `CopyWordsToGm` 修后复验 **N=1/4/40 全绿**（`SIGN_MI_FIX_DONE fail=0` · 2026-10-07T12:55Z；87 同修）。  
> **Cube 满核**：见 **§5.1**（**incubating** 交付树 `MULTI_INST` · N=20 · 18/18 PASS）。  
> 单实例双路线（含 Cube）见 **§6**。

| 参数组 | 算子 | 单实例耗时（µs） | 满核40路耗时（µs） | 并行效率 | 满核吞吐（ops/s） | N=40 正确性 |
|--------|------|-----------------:|-------------------:|---------:|------------------:|-------------|
| 44 | KeyGen | 775.835 | 785.416 | 0.9878 | 50928 | **PASS** |
| 44 | Sign | 3144.043 | 3159.943 | 0.9950 | 12658 | **PASS**（修后） |
| 44 | Verify | 970.499 | 983.680 | 0.9866 | 40664 | **PASS** |
| 65 | KeyGen | 1331.406 | 1344.747 | 0.9901 | 29745 | **PASS** |
| 65 | Sign | 2095.522 | 2112.842 | 0.9918 | 18932 | **PASS**（修后） |
| 65 | Verify | 1578.491 | 1589.832 | 0.9929 | 25160 | **PASS** |
| 87 | KeyGen | 2134.062 | 2147.103 | 0.9939 | 18630 | **PASS** |
| 87 | Sign | 3118.822 | 3136.623 | 0.9943 | 12753 | **PASS** |
| 87 | Verify | 2413.048 | 2425.589 | 0.9948 | 16491 | **PASS** |

旁证：87 行与 2026-09-30 旧表同量级（KeyGen≈2140 / Sign≈3130 / Verify≈2420 µs；满核吞吐≈1.8万 / 1.3万 / 1.6万 ops/s）。  
Sign PackSig 修复证据：`/opt/cursor/artifacts/mldsa-sign-mi-fix-run.log` · `mldsa-sign44-mi-debug.md`。

### 5.1 ML-DSA · 真机满核多实例（Cube · incubating · 44/65/87 · 2026-10-07）

> **交付树**：`examples/incubating/ml-dsa/ml-dsa-{44,65,87}/cube-ntt/exp-fips204-mldsa-{keygen,sign,verify}-cube-ntt-{ps}`（用户指定测 incubating，非探针）。  
> **契约（与 KEM cube 同构）**：`MULTI_INST=N`、1 launch；**N=1** → `blockDim=16`（BAT 跨 AIC 单例性能路径）；**N>1** → `blockDim=N`、每 AIC 一份完整算子（CubeNtt **单 AIC 串行 BAT**）。满核 **20** 路（AIC）。  
> 主口径：lean Σ Task Duration（µs）；吞吐 = `N / (ΣTD×10⁻⁶)`；η = T(1)/T(20)。**禁** host wall。  
> **η 读数注意**：T(1) 为 bat16 几何、T(20) 为串行 BAT 几何——η 反映「单例 BAT 并行 vs 满核多实例」相对墙钟，**不是**同几何下的纯并行效率；与 AIV §5 / KEM §4 **禁止横比 ops/s 绝对值**（核语义不同）。  
> 采集：`scripts/hidevlab/mldsa_incubating_cube_fullchip_taskdur.sh` · stamp `mldsa_inc_cube_fullchip_20261007T161352Z` · `MLDSA_INC_CUBE_FULLCHIP_DONE pass=18 fail=0`（2026-10-07T17:15Z）。  
> 原始表：[`artifacts/2026-10-07-mldsa-inc-cube-fullchip/results.tsv`](artifacts/2026-10-07-mldsa-inc-cube-fullchip/results.tsv)。  
> 正确性：冒烟 KeyGen-44 N=1/2 NPU 先绿；满核矩阵 **18/18**（含 Sign PackSig / KeyGenPack 本地+DataCopy；Verify `WriteOk` 对齐写；`ASCENDC_CASE_SUPPORTS_NPU=1`）。  
> 探针旁证（同契约、同日）：`mldsa_cube_fullchip_20261007T142902Z` · 18/18 · 数值与下表相差约 **1–3%**（[`artifacts/2026-10-07-mldsa-cube-fullchip/`](artifacts/2026-10-07-mldsa-cube-fullchip/)）。

| 参数组 | 算子 | 单实例耗时（µs） | 满核20路耗时（µs） | 并行效率 | 满核吞吐（ops/s） | N=20 正确性 |
|--------|------|-----------------:|-------------------:|---------:|------------------:|-------------|
| 44 | KeyGen | 888.178 | 952.859 | 0.9321 | 20989 | **PASS** |
| 44 | Sign | 2787.835 | 3451.809 | 0.8076 | 5794 | **PASS** |
| 44 | Verify | 833.977 | 918.118 | 0.9084 | 21784 | **PASS** |
| 65 | KeyGen | 1432.288 | 1504.090 | 0.9523 | 13297 | **PASS** |
| 65 | Sign | 1615.492 | 1871.097 | 0.8634 | 10689 | **PASS** |
| 65 | Verify | 1224.185 | 1300.066 | 0.9416 | 15384 | **PASS** |
| 87 | KeyGen | 2222.384 | 2296.406 | 0.9678 | 8709 | **PASS** |
| 87 | Sign | 2332.947 | 2617.632 | 0.8912 | 7640 | **PASS** |
| 87 | Verify | 1448.169 | 1556.272 | 0.9305 | 12851 | **PASS** |

读数：满核吞吐约 **0.58万–2.2万 ops/s**；η 约 **0.81–0.97**（Sign 略低，拒采环 + SyncAll 锁步）。KeyGenPack / PackSig / WriteOk 均已改为本地拼装 + 对齐 DataCopy（NPU 标量 `__gm__ uint8` 不可见）。

---

## 6. ML-DSA · 真机单实例耗时与吞吐（44/65/87 · AIV + Cube · 2026-10-07）

> 平台：HiDevLab Ascend910B3。探针：`ascendc-tests/probe-f204-{aiv-ntt,cube}-{keygen,sign,verify}-device[-{44,65,87}]`。  
> **正确性**：`run.sh -r npu` → AIV 9/9 + Cube 9/9（修后）= **18/18 PASS**。  
> **性能主口径**：lean `msprof --application` → Σ **Task Duration（µs）**；吞吐 = `1e6 / ΣTD`（单实例 N=1，取整）。  
> **禁止**用 host `[wall_sec]`（≈2.8–3.3 s，含启动/拷贝）冒充 NPU 时间。  
> 采集：`scripts/hidevlab/mldsa_npu_lean_taskdur.sh` · stamp `mldsa_npu_lean_20261007T112111Z` · `MLDSA_LEAN_DONE pass=18 fail=0`（2026-10-07T11:47Z）。  
> 原始表：[`artifacts/2026-10-07-mldsa-npu-lean/results.tsv`](artifacts/2026-10-07-mldsa-npu-lean/results.tsv)。  
> Cube `507057` 根因与修复：[`2026-10/2026-10-07-ML-DSA-cube-NPU-507057根因与修复.md`](2026-10/2026-10-07-ML-DSA-cube-NPU-507057根因与修复.md)。

| 参数组 | 算子 | AIV 耗时（µs） | Cube 耗时（µs） | AIV 吞吐（ops/s） | Cube 吞吐（ops/s） |
|--------|------|---------------:|----------------:|------------------:|-------------------:|
| 44 | KeyGen | 759.495 | 851.117 | 1317 | 1175 |
| 44 | Sign | 3230.084 | 2830.177 | 310 | 353 |
| 44 | Verify | 1004.400 | 838.937 | 996 | 1192 |
| 65 | KeyGen | 1307.686 | 1407.348 | 765 | 711 |
| 65 | Sign | 2114.443 | 1664.414 | 473 | 601 |
| 65 | Verify | 1592.092 | 1205.944 | 628 | 829 |
| 87 | KeyGen | 2137.483 | 2213.845 | 468 | 452 |
| 87 | Sign | 3132.823 | 2342.467 | 319 | 427 |
| 87 | Verify | 2409.908 | 1463.109 | 415 | 683 |

读数：单实例 NPU 实机时间在 **0.76–3.23 ms** 量级（与 §5 AIV stable N=1 一致）。Cube 在 Sign/Verify 上多数快于 AIV；KeyGen 略慢。AIV 满核见 §5；**Cube 交付树（incubating）单实例+满核见 §5.1**（与上表探针 lean 同量级，差约 1–3%）。
