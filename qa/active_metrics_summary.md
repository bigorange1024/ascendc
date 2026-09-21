# 活跃用例指标一览（SIM tick · NPU Task Duration）

| 项 | 内容 |
|----|------|
| **刷新** | **2026-09-21**（SHA3 R4 后全量 NPU 重测：1024/512/768 ×36 Σus；新旧 hash 对照表见 **B2r**） |
| **范围** | **仅活跃路径**：`graph-tests/` 现行 FIXED、`examples/incubating/` 现存 `exp-*`、`examples/stable/` Ops12 `stable-*`（1024/768/512）、`ascendc-tests/` 本层玩具 |
| **不含** | `examples/{history,frozen}/`、`graph-tests/{history,frozen}/`、`ascendc-tests/{history,frozen}/`；旧 RB-* 2-launch 对照 |
| **维护** | **只维护本文件**；验收通过后刷新对应行；见 `qa/TODO.md` **T22** |

---

# A. SIM Total tick

| 项 | 内容 |
|----|------|
| **平台** | Ascend910B4 / CAModel（`Total tick`，非 msprof） |
| **口径** | 各目录 **默认配置** 验收 tick；Decaps 按 STATUS 默认 session |
| **来源优先级** | `STATUS.md` 验收行 → 矩阵产物 / INDEX → customspec / qa 纪要 |
| **禁止** | 用 host `[wall_sec]` 填本栏 |

## A1. Ops12 · graph-tests 双路线 1-launch（★现行交付）

> 矩阵：`scripts/ops12_sim_matrix.sh` · `SIM_DIRECT=1` · `RUN_ROUNDS=2` · 2026-09-14  
> 产物：[`artifacts/ops12-sim-20260914T033218Z/SUMMARY.md`](artifacts/ops12-sim-20260914T033218Z/SUMMARY.md) · [`artifacts/ops12-SIM-REPORT.md`](artifacts/ops12-SIM-REPORT.md)

### cube-ntt

| 算子 | 目录 | SIM tick |
|------|------|----------:|
| Alg.13 PKE KeyGen | [`KG16-pke-keygen-1launch`](../graph-tests/kg_cann_ntt/KG16-pke-keygen-1launch/) | **1025870** |
| Alg.14 Encrypt | [`EN16-encrypt-1launch`](../graph-tests/enc_cann_ntt/EN16-encrypt-1launch/) | **1004665** |
| Alg.15 Decrypt | [`DN16-decrypt-1launch`](../graph-tests/dec_cann_ntt/DN16-decrypt-1launch/) | **624617** |
| Alg.16 KEM KeyGen | [`KK07-kem-keygen-1launch`](../graph-tests/kg_cann_ntt/KK07-kem-keygen-1launch/) | **1207487** |
| Alg.17 Encaps | [`EP07-encaps-1launch`](../graph-tests/enc_cann_ntt/EP07-encaps-1launch/) | **1070051** |
| Alg.18 Decaps | [`DP07-decaps-1launch`](../graph-tests/dec_cann_ntt/DP07-decaps-1launch/) | **1746282** |

### aiv-ntt

| 算子 | 目录 | SIM tick |
|------|------|----------:|
| Alg.13 PKE KeyGen | [`AK-G-pke-keygen`](../graph-tests/aiv-kem-vector-sim/AK-G-pke-keygen/) | **1275937** |
| Alg.14 Encrypt | [`AE-E-encrypt`](../graph-tests/aiv-kem-vector-sim/AE-E-encrypt/) | **1885240** |
| Alg.15 Decrypt | [`AD-D-decrypt`](../graph-tests/aiv-kem-vector-sim/AD-D-decrypt/) | **456694** |
| Alg.16 KEM KeyGen | [`AK-K-kem-keygen`](../graph-tests/aiv-kem-vector-sim/AK-K-kem-keygen/) | **1358170** |
| Alg.17 Encaps | [`AE-P-encaps`](../graph-tests/aiv-kem-vector-sim/AE-P-encaps/) | **1977624** |
| Alg.18 Decaps | [`AD-P-decaps`](../graph-tests/aiv-kem-vector-sim/AD-P-decaps/) | **2511398** |

> 图测 FIXED 为 Ops12 对照基线。**现行交付**在 `examples/stable/`（见 **A2c/A2d**）；旧 `examples/` 六算子已迁 history·frozen，**不再**登记于此。

---


## A2. examples — Ops12 stable（★现行 SIM）+ incubating 对照

### A2c. stable ML-KEM-1024（SIM Part A 2026-09-17）

> 路径根：[`examples/stable/ml-kem/ml-kem-1024/`](../examples/stable/ml-kem/ml-kem-1024/INDEX.md)。  
> 门禁：`SIM_DIRECT=1` 单算子 vs liboqs；**12/12 PASS**。产物：[`artifacts/stable-ops12-sim-20260917/`](artifacts/stable-ops12-sim-20260917/)

#### cube-ntt

| 算子 | 目录 | SIM tick |
|------|------|----------:|
| Alg.13 PKE KeyGen | [`stable-…-pke-keygen-cube-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-pke-keygen-cube-ntt-k4/) | **1025785** |
| Alg.14 Encrypt | [`…-pke-encrypt-cube-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-pke-encrypt-cube-ntt-k4/) | **1004762** |
| Alg.15 Decrypt | [`…-pke-decrypt-cube-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-pke-decrypt-cube-ntt-k4/) | **624690** |
| Alg.16 KEM KeyGen | [`…-kem-keygen-cube-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k4/) | **1207416** |
| Alg.17 Encaps | [`…-kem-encaps-cube-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k4/) | **1070149** |
| Alg.18 Decaps | [`…-kem-decaps-cube-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k4/) | **1746413** |

#### aiv-ntt

| 算子 | 目录 | SIM tick |
|------|------|----------:|
| Alg.13 PKE KeyGen | [`stable-…-pke-keygen-aiv-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-pke-keygen-aiv-ntt-k4/) | **1275936** |
| Alg.14 Encrypt | [`…-pke-encrypt-aiv-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-pke-encrypt-aiv-ntt-k4/) | **1885255** |
| Alg.15 Decrypt | [`…-pke-decrypt-aiv-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-pke-decrypt-aiv-ntt-k4/) | **456824** |
| Alg.16 KEM KeyGen | [`…-kem-keygen-aiv-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k4/) | **1358182** |
| Alg.17 Encaps | [`…-kem-encaps-aiv-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k4/) | **1977641** |
| Alg.18 Decaps | [`…-kem-decaps-aiv-ntt-k4`](../examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k4/) | **2511451** |

### A2d. stable ML-KEM-512/768（SIM Part A 2026-09-18 · `#交付#`）

> 路径根：[`examples/stable/ml-kem/ml-kem-{512,768}/`](../examples/stable/ml-kem/)。  
> 门禁：CPU + `SIM_DIRECT` vs liboqs **24/24 PASS**；Part B KEM RT **4/4**。  
> 产物：[`artifacts/stable-ops12-512-768-sim/results.tsv`](artifacts/stable-ops12-512-768-sim/results.tsv)

#### 512 · cube-ntt / aiv-ntt

| 算子 | cube tick | aiv tick |
|------|----------:|---------:|
| Alg.13 PKE KeyGen | **363332** | **411975** |
| Alg.14 Encrypt | **421316** | **783578** |
| Alg.15 Decrypt | **360644** | **283358** |
| Alg.16 KEM KeyGen | **468060** | **472196** |
| Alg.17 Encaps | **464733** | **826091** |
| Alg.18 Decaps | **844224** | **1149546** |

#### 768 · cube-ntt / aiv-ntt

| 算子 | cube tick | aiv tick |
|------|----------:|---------:|
| Alg.13 PKE KeyGen | **627911** | **760640** |
| Alg.14 Encrypt | **657113** | **1255829** |
| Alg.15 Decrypt | **493935** | **362726** |
| Alg.16 KEM KeyGen | **769136** | **845670** |
| Alg.17 Encaps | **725559** | **1332183** |
| Alg.18 Decaps | **1236087** | **1737885** |

### A2a. incubating Ops12 1024（对照；已晋级 stable）

> 路径根：[`examples/incubating/ml-kem/ml-kem-1024/`](../examples/incubating/ml-kem/ml-kem-1024/INDEX.md)。768/512 旧 incubating 在 history·frozen。

| 目录 | SIM tick | 备注 | 来源 |
|------|----------|------|------|
| [`exp-…-pke-encrypt-cube-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/cube-ntt/exp-fips203-mlkem-pke-encrypt-cube-ntt-k4/) | **1004940** | ≈ stable A2c | STATUS 2026-09-16 |
| [`exp-…-pke-encrypt-aiv-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-pke-encrypt-aiv-ntt-k4/) | **1885307** | ≈ stable A2c | STATUS 2026-09-16 |
| 其余 10× | 见 A1 / A2c | NPU×10 见 B2 | [`artifacts/incubating-ops12-npu10-20260917/`](artifacts/incubating-ops12-npu10-20260917/) |

### A2b. 积木

| 目录 | SIM tick | 备注 | 来源 |
|------|----------|------|------|
| [`exp-fips203-mlkem-ntt-cann-mix-k4`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-ntt-cann-mix-k4/) | **11032** | MIX Cube cube-ntt；bench=4 | STATUS 2026-09-16 |
| [`exp-fips203-mlkem-ntt-aiv-only-k4`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-ntt-aiv-only-k4/) | **7820** | 纯 AIV Gather；单 poly | STATUS 2026-09-16 |
| [`exp-fips203-mlkem-pke-stage1-encode-vec`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-pke-stage1-encode-vec/) | 8520 | 历史 aiv=1 剖面 | legacy-summary |
| [`exp-fips203-mlkem-pke-stage3-routea-mod-vec`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-pke-stage3-routea-mod-vec/) | 28781 | 历史 aiv=1 剖面 | legacy-summary |
| [`exp-fips203-compress-unified-int-vec-k4`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-compress-unified-int-vec-k4/) | 3377 | 向量默认 d=1；d4–11≈3382–3415 | STATUS |
| [`exp-fips203-decompress-unified-int-vec-k4`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-decompress-unified-int-vec-k4/) | 3215 | 已验 d=4；d=11 有验、未单记 | STATUS |


---

## A3. ascendc-tests 本层玩具（非 ML-KEM 交付）

> `ml-kem/` 整包与 6× hang `fix-*` 已迁 [`ascendc-tests/history/`](../ascendc-tests/history/INDEX.md)；**不再**登记 tick。

| 目录 | SIM tick | 备注 | 来源 |
|------|----------|------|------|
| [`add_custom`](../ascendc-tests/add_custom/) | 9905 | 冒烟 | legacy-summary |
| [`pass-shake128-ops-math-toy`](../ascendc-tests/pass-shake128-ops-math-toy/) | 12285 | case=abc；全 UB | STATUS |
| [`pass-shake256-ascendc-toy`](../ascendc-tests/pass-shake256-ascendc-toy/) | 12285 | case=abc；全 UB | STATUS |
| [`pass-toy-mix-s123-byteencode-k2`](../ascendc-tests/pass-toy-mix-s123-byteencode-k2/) | n/a | INDEX ✓ | INDEX |
| [`pass-merged-kyber-mix-ntt256`](../ascendc-tests/pass-merged-kyber-mix-ntt256/) | 10348 | 非 FIPS Tag5T | STATUS 2026-07-13 |
| [`pass-toy-encrypt-fsm-gate-intt1`](../ascendc-tests/pass-toy-encrypt-fsm-gate-intt1/) | 10911 | 不对正确性 | STATUS |
| [`pass-toy-encrypt-fsm-l18-skel1`](../ascendc-tests/pass-toy-encrypt-fsm-l18-skel1/) | 14193 | 不对正确性 | STATUS |
| [`pass-toy-decrypt-fsm-fused-skel1`](../ascendc-tests/pass-toy-decrypt-fsm-fused-skel1/) | 181191 | ×16；不对正确性 | STATUS |

# B. NPU Σ Task Duration

| 项 | 内容 |
|----|------|
| **刷新** | **2026-09-21**（SHA3 R4 后全量重测刷新 B2/B2s；对照表 **B2r**） |
| **平台** | Ascend910B3 真机；lean msprof `op_summary`（Σ Task Duration） |
| **口径** | 各 kernel **Task Duration** 求和（µs）= 算子端到端设备计算；**禁止**用 host `[wall_sec]` |
| **现行交付** | **B2** stable-1024 · **B2s** stable-512/768 |
| **对照** | **B2i** incubating-1024 · **B1** graph-tests（09-14） |
| **不含** | 旧 launch-reduce RB-*（已迁 `graph-tests/{history,frozen}/`） |

## B2. stable Ops12 · ML-KEM-1024（★现行 · 2026-09-21 NPU · SHA3 R4）

> 每算子编 1 次 + `SKIP_BUILD` 正确性 **5** 轮 + 1× lean msprof。**12/12 PASS**；hang=0；KEM RT 2/2。  
> 产物：`/opt/cursor/artifacts/sha3-r4-full-retest/` · 纪要：[`2026-09-21-SHA3-R4-全量Ops12-NPU重测.md`](2026-09/2026-09-21-SHA3-R4-全量Ops12-NPU重测.md)  
> 旧 hash 基线（09-17）：[`artifacts/stable-ops12-npu10-20260917/`](artifacts/stable-ops12-npu10-20260917/) · 对照见 **B2r**

### cube-ntt / aiv-ntt

| 组别 | 算子 | cube Σus | aiv Σus |
|------|------|--------:|--------:|
| PKE | Alg.13 KeyGen | **584.980** | **778.880** |
| PKE | Alg.14 Encrypt | **569.360** | **1205.000** |
| PKE | Alg.15 Decrypt | **455.960** | **320.100** |
| KEM | Alg.16 KeyGen | **684.500** | **841.760** |
| KEM | Alg.17 Encaps | **607.860** | **1242.340** |
| KEM | Alg.18 Decaps | **1085.820** | **1611.800** |

## B2s. stable Ops12 · ML-KEM-512/768（★现行 · 2026-09-21 NPU · SHA3 R4）

> 正确性 **24/24 PASS**；KEM RT **4/4 PASS**；hang=0。  
> 产物：同上 `sha3-r4-full-retest` · 旧 hash 基线（09-18）：[`artifacts/stable-ops12-512-768-npu-20260918T162036Z/`](artifacts/stable-ops12-512-768-npu-20260918T162036Z/) · 对照见 **B2r**

### 512 · cube-ntt / aiv-ntt

| 组别 | 算子 | cube Σus | aiv Σus |
|------|------|--------:|--------:|
| PKE | Alg.13 KeyGen | **207.080** | **246.620** |
| PKE | Alg.14 Encrypt | **257.640** | **481.820** |
| PKE | Alg.15 Decrypt | **259.980** | **194.760** |
| KEM | Alg.16 KeyGen | **263.460** | **276.040** |
| KEM | Alg.17 Encaps | **274.480** | **500.180** |
| KEM | Alg.18 Decaps | **545.420** | **721.560** |

### 768 · cube-ntt / aiv-ntt

| 组别 | 算子 | cube Σus | aiv Σus |
|------|------|--------:|--------:|
| PKE | Alg.13 KeyGen | **359.800** | **464.440** |
| PKE | Alg.14 Encrypt | **392.320** | **792.540** |
| PKE | Alg.15 Decrypt | **354.340** | **251.280** |
| KEM | Alg.16 KeyGen | **438.860** | **502.560** |
| KEM | Alg.17 Encaps | **420.600** | **821.440** |
| KEM | Alg.18 Decaps | **785.460** | **1113.220** |

### 参数组对照（cube Decaps Σus · R4）

| param | cube Decaps | aiv Decaps | 相对 1024 cube |
|------:|------------:|----------:|---------------:|
| 512 | 545.420 | 721.560 | ~0.50× |
| 768 | 785.460 | 1113.220 | ~0.72× |
| 1024 | 1085.820 | 1611.800 | 1.00× |

## B2r. SHA3 R4 新旧 hash · Ops12 Σus / ops/s 对照（2026-09-21）

| 项 | 内容 |
|----|------|
| **口径** | NPU Σ Task Duration（µs）；ops/s ≈ 1e6/Σus；**禁止** host_wall |
| **旧 hash** | 1024：2026-09-17 NPU×10；512/768：2026-09-18 NPU×5（R4 回灌前） |
| **新 hash** | 2026-09-21 全量重测（`798617e0` R4 OPT；1024 PKE 为 arch 修复后补测） |
| **结论** | 36 档 Δ% 中位 **+0.22%**、均值 **≈0%**、范围约 **−1.6% ~ +2.2%** → e2e **基本持平**；R4 未显著改 Ops12 墙钟级 Task Duration |

### 1024

| 算子 | 路线 | 旧 Σus | 新 Σus | Δ% | 旧 ops/s | 新 ops/s |
|------|------|-------:|-------:|----:|--------:|--------:|
| PKE KeyGen | cube | 578.980 | 584.980 | +1.0% | 1727 | 1710 |
| PKE Encrypt | cube | 574.600 | 569.360 | −0.9% | 1740 | 1756 |
| PKE Decrypt | cube | 454.360 | 455.960 | +0.4% | 2201 | 2193 |
| KEM KeyGen | cube | 680.560 | 684.500 | +0.6% | 1469 | 1461 |
| KEM Encaps | cube | 603.460 | 607.860 | +0.7% | 1657 | 1645 |
| KEM Decaps | cube | 1097.700 | 1085.820 | −1.1% | 911 | 921 |
| PKE KeyGen | aiv | 781.800 | 778.880 | −0.4% | 1279 | 1284 |
| PKE Encrypt | aiv | 1197.180 | 1205.000 | +0.7% | 835 | 830 |
| PKE Decrypt | aiv | 321.000 | 320.100 | −0.3% | 3115 | 3124 |
| KEM KeyGen | aiv | 838.840 | 841.760 | +0.3% | 1192 | 1188 |
| KEM Encaps | aiv | 1252.360 | 1242.340 | −0.8% | 798 | 805 |
| KEM Decaps | aiv | 1627.720 | 1611.800 | −1.0% | 614 | 620 |

### 512

| 算子 | 路线 | 旧 Σus | 新 Σus | Δ% | 旧 ops/s | 新 ops/s |
|------|------|-------:|-------:|----:|--------:|--------:|
| PKE KeyGen | cube | 210.440 | 207.080 | −1.6% | 4752 | 4829 |
| PKE Encrypt | cube | 252.180 | 257.640 | +2.2% | 3965 | 3881 |
| PKE Decrypt | cube | 258.760 | 259.980 | +0.5% | 3865 | 3846 |
| KEM KeyGen | cube | 262.120 | 263.460 | +0.5% | 3815 | 3796 |
| KEM Encaps | cube | 278.180 | 274.480 | −1.3% | 3595 | 3643 |
| KEM Decaps | cube | 540.760 | 545.420 | +0.9% | 1849 | 1833 |
| PKE KeyGen | aiv | 246.100 | 246.620 | +0.2% | 4063 | 4055 |
| PKE Encrypt | aiv | 480.760 | 481.820 | +0.2% | 2080 | 2075 |
| PKE Decrypt | aiv | 194.120 | 194.760 | +0.3% | 5151 | 5135 |
| KEM KeyGen | aiv | 277.300 | 276.040 | −0.5% | 3606 | 3623 |
| KEM Encaps | aiv | 501.960 | 500.180 | −0.4% | 1992 | 1999 |
| KEM Decaps | aiv | 726.980 | 721.560 | −0.7% | 1376 | 1386 |

### 768

| 算子 | 路线 | 旧 Σus | 新 Σus | Δ% | 旧 ops/s | 新 ops/s |
|------|------|-------:|-------:|----:|--------:|--------:|
| PKE KeyGen | cube | 358.980 | 359.800 | +0.2% | 2786 | 2779 |
| PKE Encrypt | cube | 388.180 | 392.320 | +1.1% | 2576 | 2549 |
| PKE Decrypt | cube | 352.960 | 354.340 | +0.4% | 2833 | 2822 |
| KEM KeyGen | cube | 433.300 | 438.860 | +1.3% | 2308 | 2279 |
| KEM Encaps | cube | 417.480 | 420.600 | +0.7% | 2395 | 2378 |
| KEM Decaps | cube | 786.800 | 785.460 | −0.2% | 1271 | 1273 |
| PKE KeyGen | aiv | 471.100 | 464.440 | −1.4% | 2123 | 2153 |
| PKE Encrypt | aiv | 790.760 | 792.540 | +0.2% | 1265 | 1262 |
| PKE Decrypt | aiv | 251.840 | 251.280 | −0.2% | 3971 | 3980 |
| KEM KeyGen | aiv | 509.360 | 502.560 | −1.3% | 1963 | 1990 |
| KEM Encaps | aiv | 824.280 | 821.440 | −0.3% | 1213 | 1217 |
| KEM Decaps | aiv | 1108.120 | 1113.220 | +0.5% | 902 | 898 |

### 采集命令

```bash
# 1024
bash scripts/cannlab/stable_ops12_npu10_taskdur.sh
# 512/768
RUN_ROUNDS=5 bash scripts/cannlab/stable_ops12_512_768_npu_taskdur.sh
SKIP_BUILD=1 NPU_TRIALS=1 bash scripts/cannlab/stable_ops12_512_768_kem_rt_npu.sh
```

## B2i. incubating Ops12 · 1024 对照（2026-09-17；已晋级 stable）

> 正确性 **12/12 PASS**；hang=0。与 **B2 stable** 偏差 <2%。  
> 路径根：[`examples/incubating/ml-kem/ml-kem-1024/`](../examples/incubating/ml-kem/ml-kem-1024/INDEX.md)。

### cube-ntt

| 组别 | 算子 | 目录 | Σ Task Duration (µs) |
|------|------|------|---------------------:|
| PKE | Alg.13 PKE KeyGen | [`…/cube-ntt/exp-…-pke-keygen-cube-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/cube-ntt/exp-fips203-mlkem-pke-keygen-cube-ntt-k4/) | **580.132** |
| PKE | Alg.14 Encrypt | [`…/pke-encrypt-cube-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/cube-ntt/exp-fips203-mlkem-pke-encrypt-cube-ntt-k4/) | **574.352** |
| PKE | Alg.15 Decrypt | [`…/pke-decrypt-cube-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/cube-ntt/exp-fips203-mlkem-pke-decrypt-cube-ntt-k4/) | **453.989** |
| KEM | Alg.16 KEM KeyGen | [`…/kem-keygen-cube-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/cube-ntt/exp-fips203-mlkem-kem-keygen-cube-ntt-k4/) | **681.114** |
| KEM | Alg.17 Encaps | [`…/kem-encaps-cube-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/cube-ntt/exp-fips203-mlkem-kem-encaps-cube-ntt-k4/) | **604.092** |
| KEM | Alg.18 Decaps | [`…/kem-decaps-cube-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/cube-ntt/exp-fips203-mlkem-kem-decaps-cube-ntt-k4/) | **1098.462** |

### aiv-ntt

| 组别 | 算子 | 目录 | Σ Task Duration (µs) |
|------|------|------|---------------------:|
| PKE | Alg.13 PKE KeyGen | [`…/aiv-ntt/exp-…-pke-keygen-aiv-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-pke-keygen-aiv-ntt-k4/) | **781.775** |
| PKE | Alg.14 Encrypt | [`…/pke-encrypt-aiv-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-pke-encrypt-aiv-ntt-k4/) | **1198.524** |
| PKE | Alg.15 Decrypt | [`…/pke-decrypt-aiv-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-pke-decrypt-aiv-ntt-k4/) | **320.466** |
| KEM | Alg.16 KEM KeyGen | [`…/kem-keygen-aiv-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-keygen-aiv-ntt-k4/) | **838.737** |
| KEM | Alg.17 Encaps | [`…/kem-encaps-aiv-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-encaps-aiv-ntt-k4/) | **1253.065** |
| KEM | Alg.18 Decaps | [`…/kem-decaps-aiv-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-decaps-aiv-ntt-k4/) | **1628.072** |

### 读图要点

- 与 09-14 graph-tests Ops12 同量级（偏差 <2%）；incubating→stable 晋级**未伤**设备算时。
- **Encaps ≈ Encrypt + FO**；**KEM KeyGen ≈ PKE KeyGen + H(ek)/拼 dk**。
- cube 上 KeyGen≈Encrypt → **KEM KeyGen > Encaps**；aiv 上 Encrypt 更贵 → **Encaps ≫ KEM KeyGen**。

## B1. graph-tests Ops12 · 双路线 1-launch（2026-09-14 对照）

> `SKIP_BUILD=1` `RUN_ROUNDS=30` + 每算子 1× lean msprof。正确性 **12/12 PASS**；**hang=0**。  
> 来源：[`2026-09-14-ops12-npu30-task-duration.md`](2026-09/2026-09-14-ops12-npu30-task-duration.md) · [`artifacts/ops12-npu30-20260914T061321Z/`](artifacts/ops12-npu30-20260914T061321Z/)

### cube-ntt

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