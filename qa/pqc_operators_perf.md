# PQC 算子性能一览（精简）

**刷新**：2026-10-08  
**范围**：仅 **ML-KEM（含 PKE）** 与 **ML-DSA** 顶层算子；两条实现路线：AIV NTT（aiv-ntt）、Cube NTT（cube-ntt）。  
**不含**：积木用例、玩具用例、图测历史对照、哈希实现新旧对照、已晋级旁证。  
**本文件为现行唯一性能表**。旧全量台账已归档：[`../docs/history/notes/qa-active-metrics-summary-2026-10.md`](../docs/history/notes/qa-active-metrics-summary-2026-10.md)（不再维护）。

**怎么读数**

| 指标 | 含义 |
|------|------|
| 模拟器时钟周期 | CAModel 报的 `Total tick`，只用于软件模拟对比，**不能**当成真机微秒 |
| 真机任务耗时 | lean msprof 对各 kernel 的 Task Duration 求和，单位微秒（µs） |
| 单核吞吐（ops/s） | N=1 时：`1 / (ΣTD × 10⁻⁶)`，取整（单用例） |
| 满核吞吐（ops/s） | N=满核时：`N / (ΣTD × 10⁻⁶)`，取整 |
| 并行效率 | 单实例真机任务耗时 ÷ 满核真机任务耗时；越接近 1 越好（理想并行时墙时间几乎不随实例数变长） |
| 满核实例数 | AIV 路线一次最多 **40** 路；Cube 路线一次最多 **20** 路。两路线核数不同，**不要直接比满核吞吐绝对值** |
| host `[wall_sec]` | 整机二进制墙钟（含启动/拷贝），**不是** lean ΣTD；**禁止**填性能栏 |
| ML-DSA 真机 | 只认 `examples/`：**stable AIV §5**；**Cube NPU §5.1a（stable）** / §5.1（incubating 旁证）；**incubating AIV §5.2**；单实例对照 **§6** |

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
> 主口径：lean Σ Task Duration（µs）；单核吞吐 = `1/(ΣTD×10⁻⁶)`；满核吞吐 = `N/(ΣTD×10⁻⁶)`；η = T(1)/T(40)。**禁** host wall。  
> 采集：`scripts/hidevlab/mldsa_aiv_fullchip_taskdur.sh` · stamp `mldsa_aiv_fullchip_20261007T115345Z`（Sign-44/65 N=40 lean 初采曾跳过正确性）。  
> 原始表：[`artifacts/2026-10-07-mldsa-aiv-fullchip/results_merged.tsv`](artifacts/2026-10-07-mldsa-aiv-fullchip/results_merged.tsv)。  
> **Sign 满核正确性**：初测 Sign-44/65 N≥4 golden FAIL（`PackSig` 标量 `__gm__ uint8` 丢字节）→ 本地拼装 + `CopyWordsToGm` 修后复验 **N=1/4/40 全绿**（`SIGN_MI_FIX_DONE fail=0` · 2026-10-07T12:55Z；87 同修）。  
> **Cube 满核**：主表 **§5.1a（stable）**；incubating 旁证 **§5.1**。**incubating AIV 满核**：见 **§5.2**。单实例 AIV↔Cube 对照见 **§6**。

| 参数组 | 算子 | 单核耗时（µs） | 单核吞吐（ops/s） | 满核40路耗时（µs） | 并行效率 | 满核吞吐（ops/s） | N=40 正确性 |
|--------|------|--------------:|------------------:|-------------------:|---------:|------------------:|-------------|
| 44 | KeyGen | 775.835 | 1289 | 785.416 | 0.9878 | 50928 | **PASS** |
| 44 | Sign | 3144.043 | 318 | 3159.943 | 0.9950 | 12658 | **PASS**（修后） |
| 44 | Verify | 970.499 | 1030 | 983.680 | 0.9866 | 40664 | **PASS** |
| 65 | KeyGen | 1331.406 | 751 | 1344.747 | 0.9901 | 29745 | **PASS** |
| 65 | Sign | 2095.522 | 477 | 2112.842 | 0.9918 | 18932 | **PASS**（修后） |
| 65 | Verify | 1578.491 | 634 | 1589.832 | 0.9929 | 25160 | **PASS** |
| 87 | KeyGen | 2134.062 | 469 | 2147.103 | 0.9939 | 18630 | **PASS** |
| 87 | Sign | 3118.822 | 321 | 3136.623 | 0.9943 | 12753 | **PASS** |
| 87 | Verify | 2413.048 | 414 | 2425.589 | 0.9948 | 16491 | **PASS** |

旁证：87 行与 2026-09-30 旧表同量级（KeyGen≈2140 / Sign≈3130 / Verify≈2420 µs；满核吞吐≈1.8万 / 1.3万 / 1.6万 ops/s）。  
Sign PackSig 修复证据：`/opt/cursor/artifacts/mldsa-sign-mi-fix-run.log` · `mldsa-sign44-mi-debug.md`。

### 5.1a ML-DSA · 真机满核多实例（Cube · stable · 44/65/87 · 2026-10-08）

> **交付树**：`examples/stable/ml-dsa/ml-dsa-{44,65,87}/cube-ntt/stable-fips204-mldsa-{keygen,sign,verify}-cube-ntt-{ps}`。  
> **契约（与 KEM cube / incubating §5.1 同构）**：`MULTI_INST=N`、1 launch；**N=1** → `blockDim=16`（BAT 跨 AIC 单例性能路径）；**N>1** → `blockDim=N`、每 AIC 一份完整算子（CubeNtt **单 AIC 串行 BAT**）。满核 **20** 路（AIC）。  
> 主口径：lean Σ Task Duration（µs）；单核吞吐 = `1/(ΣTD×10⁻⁶)`；满核吞吐 = `N/(ΣTD×10⁻⁶)`；η = T(1)/T(20)。**禁** host wall。  
> **η 读数注意**：T(1) 为 bat16 几何、T(20) 为串行 BAT 几何——η 反映「单例 BAT 并行 vs 满核多实例」相对墙钟，**不是**同几何下的纯并行效率；与 AIV §5 / KEM §4 **禁止横比满核 ops/s 绝对值**（核语义不同）。  
> 采集：`scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh` · stamp `mldsa_stable_cube_fullchip_20261008T005836Z` · `MLDSA_STABLE_CUBE_FULLCHIP_DONE pass=18 fail=0`（2026-10-08T02:13Z · HiDevLab Ascend910B3）。  
> 原始表：[`artifacts/2026-10-08-mldsa-stable-cube-fullchip/results.tsv`](artifacts/2026-10-08-mldsa-stable-cube-fullchip/results.tsv)。  
> 正确性：满核矩阵 **18/18**（含 Sign PackSig / KeyGenPack 本地+DataCopy；Verify `WriteOk` 对齐写；`ASCENDC_CASE_SUPPORTS_NPU=1`）。与 incubating §5.1 同量级（差约 1–3%）。

| 参数组 | 算子 | 单核耗时（µs） | 单核吞吐（ops/s） | 满核20路耗时（µs） | 并行效率 | 满核吞吐（ops/s） | N=20 正确性 |
|--------|------|--------------:|------------------:|-------------------:|---------:|------------------:|-------------|
| 44 | KeyGen | 877.220 | 1140 | 944.180 | 0.9291 | 21182 | **PASS** |
| 44 | Sign | 2855.440 | 350 | 3447.380 | 0.8283 | 5802 | **PASS** |
| 44 | Verify | 834.120 | 1199 | 909.540 | 0.9171 | 21989 | **PASS** |
| 65 | KeyGen | 1430.040 | 699 | 1502.600 | 0.9517 | 13310 | **PASS** |
| 65 | Sign | 1650.660 | 606 | 1861.120 | 0.8869 | 10746 | **PASS** |
| 65 | Verify | 1207.720 | 828 | 1297.000 | 0.9312 | 15420 | **PASS** |
| 87 | KeyGen | 2226.940 | 449 | 2293.620 | 0.9709 | 8720 | **PASS** |
| 87 | Sign | 2319.120 | 431 | 2602.120 | 0.8912 | 7686 | **PASS** |
| 87 | Verify | 1438.420 | 695 | 1552.360 | 0.9266 | 12884 | **PASS** |

读数：单核吞吐约 **350–1199 ops/s**；满核吞吐约 **0.58万–2.2万 ops/s**；η 约 **0.83–0.97**（Sign 略低，拒采环 + SyncAll 锁步）。**Cube stable NPU 交付完成**。

### 5.1 ML-DSA · 真机满核多实例（Cube · incubating · 44/65/87 · 2026-10-07）

> **旁证树**（晋级前）：`examples/incubating/ml-dsa/ml-dsa-{44,65,87}/cube-ntt/exp-fips204-mldsa-{keygen,sign,verify}-cube-ntt-{ps}`。主交付数字以 **§5.1a stable** 为准。  
> **契约**同 §5.1a。采集：`scripts/hidevlab/mldsa_incubating_cube_fullchip_taskdur.sh` · stamp `mldsa_inc_cube_fullchip_20261007T161352Z` · `MLDSA_INC_CUBE_FULLCHIP_DONE pass=18 fail=0`（2026-10-07T17:15Z）。  
> 原始表：[`artifacts/2026-10-07-mldsa-inc-cube-fullchip/results.tsv`](artifacts/2026-10-07-mldsa-inc-cube-fullchip/results.tsv)。

| 参数组 | 算子 | 单核耗时（µs） | 单核吞吐（ops/s） | 满核20路耗时（µs） | 并行效率 | 满核吞吐（ops/s） | N=20 正确性 |
|--------|------|--------------:|------------------:|-------------------:|---------:|------------------:|-------------|
| 44 | KeyGen | 888.178 | 1126 | 952.859 | 0.9321 | 20989 | **PASS** |
| 44 | Sign | 2787.835 | 359 | 3451.809 | 0.8076 | 5794 | **PASS** |
| 44 | Verify | 833.977 | 1199 | 918.118 | 0.9084 | 21784 | **PASS** |
| 65 | KeyGen | 1432.288 | 698 | 1504.090 | 0.9523 | 13297 | **PASS** |
| 65 | Sign | 1615.492 | 619 | 1871.097 | 0.8634 | 10689 | **PASS** |
| 65 | Verify | 1224.185 | 817 | 1300.066 | 0.9416 | 15384 | **PASS** |
| 87 | KeyGen | 2222.384 | 450 | 2296.406 | 0.9678 | 8709 | **PASS** |
| 87 | Sign | 2332.947 | 429 | 2617.632 | 0.8912 | 7640 | **PASS** |
| 87 | Verify | 1448.169 | 691 | 1556.272 | 0.9305 | 12851 | **PASS** |

读数：与 §5.1a stable 同量级（差约 1–3%）。KeyGenPack / PackSig / WriteOk 均已改为本地拼装 + 对齐 DataCopy（NPU 标量 `__gm__ uint8` 不可见）。

### 5.2 ML-DSA · 真机满核多实例（AIV · incubating · 44/65/87 · 2026-10-07）

> **交付树**：`examples/incubating/ml-dsa/ml-dsa-{44,65,87}/aiv-ntt/exp-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-{ps}`。  
> 契约同 §5：`MULTI_INST=N`、`blockDim=N`、每 AIV 1 份完整算子；满核 **40** 路。  
> 主口径：lean Σ Task Duration（µs）；单核吞吐 = `1/(ΣTD×10⁻⁶)`；满核吞吐 = `N/(ΣTD×10⁻⁶)`；η = T(1)/T(40)。**禁** host wall。  
> 采集：`TREE=incubating bash scripts/hidevlab/mldsa_aiv_fullchip_taskdur.sh` · stamp `mldsa_aiv_fullchip_20261007T174439Z` + Sign-87 N=1 补采 `mldsa_inc_aiv_sign87_n1_fix_20261007T180650Z` · **18/18 PASS**。  
> 原始表：[`artifacts/2026-10-07-mldsa-inc-aiv-fullchip/results.tsv`](artifacts/2026-10-07-mldsa-inc-aiv-fullchip/results.tsv)。  
> 本轮回灌：Sign PackSig 本地+`CopyWordsToGm`（与 stable 同修）；87 Sign Host 对齐无 `nIters` 的 kernel ABI（incubating 曾保留 RUN_ITERS 形参导致 N=1 编不过）。

| 参数组 | 算子 | 单核耗时（µs） | 单核吞吐（ops/s） | 满核40路耗时（µs） | 并行效率 | 满核吞吐（ops/s） | N=40 正确性 |
|--------|------|--------------:|------------------:|-------------------:|---------:|------------------:|-------------|
| 44 | KeyGen | 777.696 | 1286 | 784.316 | 0.9916 | 51000 | **PASS** |
| 44 | Sign | 3196.804 | 313 | 3214.024 | 0.9946 | 12445 | **PASS** |
| 44 | Verify | 971.599 | 1029 | 981.479 | 0.9899 | 40755 | **PASS** |
| 65 | KeyGen | 1335.887 | 749 | 1344.647 | 0.9935 | 29748 | **PASS** |
| 65 | Sign | 2082.102 | 480 | 2093.222 | 0.9947 | 19109 | **PASS** |
| 65 | Verify | 1584.491 | 631 | 1589.072 | 0.9971 | 25172 | **PASS** |
| 87 | KeyGen | 2183.204 | 458 | 2197.304 | 0.9936 | 18204 | **PASS** |
| 87 | Sign | 3070.302 | 326 | 3082.882 | 0.9959 | 12975 | **PASS** |
| 87 | Verify | 2381.568 | 420 | 2391.988 | 0.9956 | 16722 | **PASS** |

读数：单核吞吐约 **313–1286 ops/s**；与 §5 stable AIV 同量级（η≈0.99；满核吞吐约 **1.2万–5.1万 ops/s**）。incubating / stable AIV 数值差约 **1% 内**。

---

## 6. ML-DSA · 真机单实例对照（examples · AIV vs Cube · 2026-10-07）

> **只列 `examples/`**，不用探针。  
> AIV = `examples/stable/.../aiv-ntt` 的 N=1（§5）；Cube = `examples/stable/.../cube-ntt` 的 N=1（§5.1a）。  
> 吞吐 = `1e6 / ΣTD`（取整）。满核分别见 §5 / §5.1a；incubating AIV 单实例见 §5.2（与 stable 差约 1%，不另列）。  
> **禁** host wall；AIV↔Cube **禁止横比满核 ops/s**（40 vs 20 核语义不同），本表仅单实例。

| 参数组 | 算子 | AIV stable 耗时（µs） | AIV 单核吞吐 | Cube stable 耗时（µs） | Cube 单核吞吐 |
|--------|------|---------------------:|-------------:|-----------------------:|--------------:|
| 44 | KeyGen | 775.835 | 1289 | 877.220 | 1140 |
| 44 | Sign | 3144.043 | 318 | 2855.440 | 350 |
| 44 | Verify | 970.499 | 1030 | 834.120 | 1199 |
| 65 | KeyGen | 1331.406 | 751 | 1430.040 | 699 |
| 65 | Sign | 2095.522 | 477 | 1650.660 | 606 |
| 65 | Verify | 1578.491 | 634 | 1207.720 | 828 |
| 87 | KeyGen | 2134.062 | 469 | 2226.940 | 449 |
| 87 | Sign | 3118.822 | 321 | 2319.120 | 431 |
| 87 | Verify | 2413.048 | 414 | 1438.420 | 695 |

读数：单核耗时约 **0.78–3.14 ms**；单核吞吐约 **318–1289 (AIV)** / **350–1199 (Cube)** ops/s。Cube 在 Sign/Verify 多数更快；KeyGen 略慢于 AIV。
