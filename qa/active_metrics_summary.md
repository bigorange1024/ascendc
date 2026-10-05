# 活跃用例指标一览（SIM tick · NPU Task Duration）

| 项 | 内容 |
|----|------|
| **刷新** | **2026-10-05**（**A3b** ML-DSA cube-ntt Device SIM · 与 **A3a** aiv 对照；NPU 仍 NA）· 此前 **2026-09-30** **A3a/B3a** · Ops12 **B2/B2s** 仍 2026-09-21 |
| **范围** | **仅活跃路径**：`graph-tests/` 现行 FIXED、`examples/incubating/` 现存 `exp-*`、`examples/stable/` Ops12 `stable-*`（1024/768/512）、`ascendc-tests/` 本层玩具（含 DSA-44/65/87 aiv+**cube** · KEM T23 多实例探针） |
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

### A3a. ML-DSA aiv-ntt Device SIM（44/65/87 · 2026-09-30）

> 口径：CAModel `Total tick` · 默认 `*_NTT=aiv` · 1-launch AIV_ONLY。  
> 44 证据：`/opt/cursor/artifacts/{keygen,sign,verify}-device-44-*.log` · STATUS 2026-09-30。  
> 65/87：各探针 `STATUS.md`。

| 参数组 | KeyGen | Sign | Verify accept | Verify reject |
|--------|-------:|-----:|--------------:|--------------:|
| **ML-DSA-44** | **1577075** | **6732003** | **2102017** | **2320635** |
| **ML-DSA-65** | **2761251** | **4465110** | **3433926** | **3123639** |
| **ML-DSA-87** | **4406339** | **6550017** | **5061929** | **4981324** |

| 44 探针 | SIM tick | host wall_sec（参考，禁冒充 NPU） | 日志 |
|---------|---------:|----------------------------------:|------|
| [`keygen-device-44`](../ascendc-tests/probe-f204-aiv-ntt-keygen-device-44/) | **1577075** | 251.272 | `keygen44-device-sim.log` |
| [`sign-device-44`](../ascendc-tests/probe-f204-aiv-ntt-sign-device-44/) | **6732003** | 1242.780 | `sign-device-44-sim.log` |
| [`verify-device-44` accept](../ascendc-tests/probe-f204-aiv-ntt-verify-device-44/) | **2102017** | 372.021 | `verify-device-44-sim.log` |
| [`verify-device-44` reject](../ascendc-tests/probe-f204-aiv-ntt-verify-device-44/) | **2320635** | 436.393 | `verify-device-44-sim-reject.log` |

### A3b. ML-DSA cube-ntt Device SIM（44/65/87 · 2026-10-05）

> 口径：CAModel `Total tick` · **1 MIX = 1 用例** · `MIX_AIC_1_2` · 禁把本表外推 NPU µs。  
> 证据：各 `probe-f204-cube-*-device-*/STATUS.md` · `/opt/cursor/artifacts/{sign*,cube-verify-*}` · 对照笔记 [`docs/notes/F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md`](../docs/notes/F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md)。  
> CT：`T-MLDSA-CUBE-{KEYGEN,SIGN,VERIFY}-WAVE` Stop · Reviewer PASS；**NPU ≥2026-10-08**。

#### 总表（cube）

| 参数组 | KeyGen | Sign | Verify accept | Verify reject |
|--------|-------:|-----:|--------------:|--------------:|
| **ML-DSA-44** | **1929816** | **7468511** | **2106910** | **2329598** |
| **ML-DSA-65** | **3045077** | **4187034** | **2897088** | **2530317** |
| **ML-DSA-87** | **4796382** | **5013436** | **3548417** | **3488891** |

#### aiv → cube（同参数组 · Δ%）

| 算子 | 44 | 65 | 87 |
|------|----:|----:|----:|
| KeyGen | +22% | +10% | +9% |
| Sign | +11% | **−6%** | **−23%** |
| Verify accept | ≈0% | **−16%** | **−30%** |
| Verify reject | ≈0% | **−19%** | **−30%** |

#### 探针路径

| 探针 | SIM tick | 备注 |
|------|---------:|------|
| [`cube-keygen-device-44`](../ascendc-tests/probe-f204-cube-keygen-device-44/) | **1929816** | ACVP tc0 |
| [`cube-keygen-device-65`](../ascendc-tests/probe-f204-cube-keygen-device-65/) | **3045077** | ACVP tc0 |
| [`cube-keygen-device-87`](../ascendc-tests/probe-f204-cube-keygen-device-87/) | **4796382** | ACVP tc0 |
| [`cube-sign-device-44`](../ascendc-tests/probe-f204-cube-sign-device-44/) | **7468511** | tg8 tc106 |
| [`cube-sign-device-65`](../ascendc-tests/probe-f204-cube-sign-device-65/) | **4187034** | tg10 tc136 · sk 分墙 |
| [`cube-sign-device-87`](../ascendc-tests/probe-f204-cube-sign-device-87/) | **5013436** | tg12 tc166 |
| [`cube-verify-device-44` accept/reject](../ascendc-tests/probe-f204-cube-verify-device-44/) | **2106910** / **2329598** | tg8 tc108 / tc106 |
| [`cube-verify-device-65` accept/reject](../ascendc-tests/probe-f204-cube-verify-device-65/) | **2897088** / **2530317** | tg10 tc139 / tc136 |
| [`cube-verify-device-87` accept/reject](../ascendc-tests/probe-f204-cube-verify-device-87/) | **3548417** / **3488891** | tg12 tc169 / tc166 |

# B. NPU Σ Task Duration

| 项 | 内容 |
|----|------|
| **刷新** | **2026-10-05**（注明 **B3b** cube DSA NPU **待采**）· **2026-09-30**（**B3a** DSA aiv-ntt MULTI_INST）· **2026-09-29**（**B3** SV · **B4** KEM 满核）· 单实例 **B2/B2s** 仍 2026-09-21 SHA3 R4 |
| **平台** | Ascend910B3 真机；lean msprof `op_summary`（Σ Task Duration） |
| **口径** | 各 kernel **Task Duration** 求和（µs）= 算子端到端设备计算；吞吐 `ops/s = round(N/(ΣTD×10⁻⁶))`（**个位整数**）；η=`T(1)/T(N)`；**禁止**用 host `[wall_sec]` |
| **现行交付** | **B3a** DSA-87 aiv-ntt（KeyGen/Sign/Verify · MULTI_INST）· **B3** DSA SV 对照 · **B4** KEM 满核 · **B2**/**B2s** Ops12 |
| **对照** | **B2r** SHA3 R4 新旧 · **B2i** incubating-1024 · **B1** graph-tests（09-14） |
| **待采** | **B3b** ML-DSA cube-ntt vs aiv 同向量单核（计划 [`F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md`](../docs/notes/F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md)；国庆下电） |
| **不含** | 旧 launch-reduce RB-*（已迁 `graph-tests/{history,frozen}/`） |

## B3b. ML-DSA cube-ntt · NPU（占位 · ≥2026-10-08）

> 远程真机国庆下电。A3b SIM 已绿；**本表全部 NA**，禁止用 A3b tick 冒充 µs。  
> 上机后填同向量 `task_duration`（KeyGen/Sign/Verify ×44/65/87 ×cube+aiv；Verify 含 accept+reject）。

| 参数组 | 路线 | KeyGen Σus | Sign Σus | Verify accept Σus | Verify reject Σus |
|--------|------|----------:|---------:|------------------:|------------------:|
| 44/65/87 | cube | **NA** | **NA** | **NA** | **NA** |
| 44/65/87 | aiv（对照） | 见 B3/B3a（仅 87 已有历史点） | 同上 | 同上 | 同上 |

## B3a. ML-DSA-87 aiv-ntt · KeyGen/Sign/Verify · MULTI_INST（★现行 · 2026-09-30 NPU）

> 契约：`blockDim=N` · 每 AIV 1 份完整算子；满核 **N≤40**。路径：`examples/{stable,incubating}/ml-dsa/ml-dsa-87/aiv-ntt/*-aiv-ntt-87/`。  
> KeyGen tip `902e3908`（`CopyWordsToGm` MTE3 刷 pk）。正确性：三算子 ×双树 · **mi=1/40 PASS**。  
> lean：KeyGen `dsa87_keygen_lean_20260930T080123Z`；Sign/Verify `dsa87_sv_lean_20260930T082745Z`（tip `b2e83cad`）。  
> 纪要：[`2026-09-30-ML-DSA87-incubating-aiv-ntt-customspec.md`](2026-09/2026-09-30-ML-DSA87-incubating-aiv-ntt-customspec.md)

### B3a.1 全量明细（个位 ops/s）

| 树 | 算子 | N | 正确性 | ΣTD (µs) | η | **ops/s** |
|----|------|--:|:------:|--------:|------:|----------:|
| stable | KeyGen | 1 | PASS | **2138.700** | 1.0000 | **468** |
| stable | KeyGen | 40 | PASS | **2151.940** | 0.9938 | **18588** |
| stable | Sign | 1 | PASS | **3124.680** | 1.0000 | **320** |
| stable | Sign | 40 | PASS | **3134.820** | 0.9968 | **12760** |
| stable | Verify | 1 | PASS | **2417.200** | 1.0000 | **414** |
| stable | Verify | 40 | PASS | **2427.220** | 0.9959 | **16480** |
| incubating | KeyGen | 1 | PASS | **2169.540** | 1.0000 | **461** |
| incubating | KeyGen | 40 | PASS | **2186.920** | 0.9921 | **18291** |
| incubating | Sign | 1 | PASS | **3118.600** | 1.0000 | **321** |
| incubating | Sign | 40 | PASS | **3140.360** | 0.9931 | **12737** |
| incubating | Verify | 1 | PASS | **2416.780** | 1.0000 | **414** |
| incubating | Verify | 40 | PASS | **2429.120** | 0.9949 | **16467** |

### B3a.2 读图

- 满核 η 均 **≥0.99** → 近似理想并行（非串行×40）。
- stable 满核吞吐：KeyGen **~1.86×10⁴**/s · Sign **~1.28×10⁴**/s · Verify **~1.65×10⁴**/s。
- KeyGen 修复前后 mi=1 ΣTD 持平；Sign/Verify mi=1 与 09-30 早先 `dsa-mi` 同量级。

## B3. ML-DSA-87 · KeyGen + Sign（标量 vs 向量 · 对照 · 2026-09-29 NPU）

> 机：CANNLab Ascend910B3 · `ASCEND_DEVICE_ID=0` · 脚本 `scripts/cannlab/dsa87_scalar_vector_npu_ab.sh`  
> stamp：`dsa87_scalar_vector_npu_20260929T092557Z` · 纪要：[`2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md`](2026-09/2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md) · TSV：[`artifacts/2026-09-29-full-npu/dsa_scalar_vector_results.tsv`](artifacts/2026-09-29-full-npu/dsa_scalar_vector_results.tsv)  
> 正确性：ACVP PASS（KeyGen tc0；Sign tg12 tc166）· **单实例对照**；MULTI_INST 全量表见 **B3a**

| 探针 | 路径 | Σ Task Duration (µs) | ops/s（N=1） |
|------|------|---------------------:|------------:|
| KeyGen GM | Gather 向量（设备无标量 NTT 开关） | **2134.580** | **468** |
| Sign | `SIGN_NTT=aiv` Wire V2 | **3113.700** | **321** |
| Sign | `SIGN_NTT=scalar` S3 | **3595.520** | **278** |

- Sign **scalar/aiv ≈ 1.155×**（向量更快）
- 对照（09-25 KeyGen ub/gm）：ub **2926.600** / gm **2287.200**（本表 KeyGen 为 Wire 路径 GM）

## B4. ML-KEM 满核多实例 · KeyGen/Encaps/Decaps ×512/768/1024 ×aiv+cube（★现行 · 2026-09-29 NPU）

> 契约：每 AI Core / AIV **1 完整算子实例**（`blockDim=N` + stride）；aiv 满核 **N=40**；cube 满核 **N=20**。η = T(1)/T(N)。  
> 脚本：`scripts/cannlab/kem_fullchip_all_params_taskdur.sh` · `OPS=keygen encaps decaps` · `ROUTES_AE=aiv cube`  
> stamp：KeyGen+AE aiv `kem_fullchip_all_20260929T085540Z` · AE cube `kem_fullchip_all_20260929T094826Z`  
> 纪要：[`2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md`](2026-09/2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md) · 合并 TSV：[`artifacts/2026-09-29-full-npu/kem_fullchip_combined_ops_int.tsv`](artifacts/2026-09-29-full-npu/kem_fullchip_combined_ops_int.tsv)  
> **禁止** aiv/cube 满核 ops/s 直接横比（核数 40 vs 20）

### B4.1 满核点总表（个位 ops/s）

#### KeyGen

| 参数 | 路线 | N | ΣTD (µs) | η | **ops/s** |
|------|------|--:|--------:|------:|----------:|
| 512 | aiv | 40 | 281.700 | 0.9673 | **141995** |
| 512 | cube | 20 | 288.760 | 0.8915 | **69262** |
| 768 | aiv | 40 | 513.720 | 0.9765 | **77863** |
| 768 | cube | 20 | 466.940 | 0.9260 | **42832** |
| 1024 | aiv | 40 | 850.300 | 0.9882 | **47042** |
| 1024 | cube | 20 | 706.560 | 0.9593 | **28306** |

#### Encaps

| 参数 | 路线 | N | ΣTD (µs) | η | **ops/s** |
|------|------|--:|--------:|------:|----------:|
| 512 | aiv | 40 | 510.820 | 0.9798 | **78305** |
| 512 | cube | 20 | 319.660 | 0.8532 | **62566** |
| 768 | aiv | 40 | 833.640 | 0.9845 | **47982** |
| 768 | cube | 20 | 453.480 | 0.9174 | **44103** |
| 1024 | aiv | 40 | 1240.880 | 0.9906 | **32235** |
| 1024 | cube | 20 | 652.600 | 0.9430 | **30647** |

#### Decaps

| 参数 | 路线 | N | ΣTD (µs) | η | **ops/s** |
|------|------|--:|--------:|------:|----------:|
| 512 | aiv | 40 | 729.800 | 0.9878 | **54810** |
| 512 | cube | 20 | 600.500 | 0.9010 | **33306** |
| 768 | aiv | 40 | 1118.040 | 0.9927 | **35777** |
| 768 | cube | 20 | 837.660 | 0.9161 | **23876** |
| 1024 | aiv | 40 | 1626.180 | 0.9933 | **24598** |
| 1024 | cube | 20 | 1123.540 | 0.9461 | **17801** |

### B4.2 全量明细（N=1 / 2 / 满核 · 个位 ops/s）

| 参数 | 算子 | 路线 | N | ΣTD (µs) | η | ops/s |
|------|------|------|--:|--------:|------:|------:|
| 512 | KeyGen | aiv | 1 | 272.500 | 1.0000 | 3670 |
| 512 | KeyGen | aiv | 2 | 273.340 | 0.9969 | 7317 |
| 512 | KeyGen | aiv | 40 | 281.700 | 0.9673 | 141995 |
| 512 | KeyGen | cube | 1 | 257.440 | 1.0000 | 3884 |
| 512 | KeyGen | cube | 2 | 260.340 | 0.9889 | 7682 |
| 512 | KeyGen | cube | 20 | 288.760 | 0.8915 | 69262 |
| 768 | KeyGen | aiv | 1 | 501.640 | 1.0000 | 1993 |
| 768 | KeyGen | aiv | 2 | 503.100 | 0.9971 | 3975 |
| 768 | KeyGen | aiv | 40 | 513.720 | 0.9765 | 77863 |
| 768 | KeyGen | cube | 1 | 432.400 | 1.0000 | 2313 |
| 768 | KeyGen | cube | 2 | 435.460 | 0.9930 | 4593 |
| 768 | KeyGen | cube | 20 | 466.940 | 0.9260 | 42832 |
| 1024 | KeyGen | aiv | 1 | 840.260 | 1.0000 | 1190 |
| 1024 | KeyGen | aiv | 2 | 841.660 | 0.9983 | 2376 |
| 1024 | KeyGen | aiv | 40 | 850.300 | 0.9882 | 47042 |
| 1024 | KeyGen | cube | 1 | 677.780 | 1.0000 | 1475 |
| 1024 | KeyGen | cube | 2 | 679.460 | 0.9975 | 2944 |
| 1024 | KeyGen | cube | 20 | 706.560 | 0.9593 | 28306 |
| 512 | Encaps | aiv | 1 | 500.480 | 1.0000 | 1998 |
| 512 | Encaps | aiv | 2 | 498.820 | 1.0033 | 4009 |
| 512 | Encaps | aiv | 40 | 510.820 | 0.9798 | 78305 |
| 512 | Encaps | cube | 1 | 272.740 | 1.0000 | 3666 |
| 512 | Encaps | cube | 2 | 276.020 | 0.9881 | 7246 |
| 512 | Encaps | cube | 20 | 319.660 | 0.8532 | 62566 |
| 768 | Encaps | aiv | 1 | 820.680 | 1.0000 | 1219 |
| 768 | Encaps | aiv | 2 | 820.500 | 1.0002 | 2438 |
| 768 | Encaps | aiv | 40 | 833.640 | 0.9845 | 47982 |
| 768 | Encaps | cube | 1 | 416.000 | 1.0000 | 2404 |
| 768 | Encaps | cube | 2 | 418.500 | 0.9940 | 4779 |
| 768 | Encaps | cube | 20 | 453.480 | 0.9174 | 44103 |
| 1024 | Encaps | aiv | 1 | 1229.200 | 1.0000 | 814 |
| 1024 | Encaps | aiv | 2 | 1229.820 | 0.9995 | 1626 |
| 1024 | Encaps | aiv | 40 | 1240.880 | 0.9906 | 32235 |
| 1024 | Encaps | cube | 1 | 615.400 | 1.0000 | 1625 |
| 1024 | Encaps | cube | 2 | 618.040 | 0.9957 | 3236 |
| 1024 | Encaps | cube | 20 | 652.600 | 0.9430 | 30647 |
| 512 | Decaps | aiv | 1 | 720.900 | 1.0000 | 1387 |
| 512 | Decaps | aiv | 2 | 720.180 | 1.0010 | 2777 |
| 512 | Decaps | aiv | 40 | 729.800 | 0.9878 | 54810 |
| 512 | Decaps | cube | 1 | 541.080 | 1.0000 | 1848 |
| 512 | Decaps | cube | 2 | 544.920 | 0.9930 | 3670 |
| 512 | Decaps | cube | 20 | 600.500 | 0.9010 | 33306 |
| 768 | Decaps | aiv | 1 | 1109.900 | 1.0000 | 901 |
| 768 | Decaps | aiv | 2 | 1108.920 | 1.0009 | 1804 |
| 768 | Decaps | aiv | 40 | 1118.040 | 0.9927 | 35777 |
| 768 | Decaps | cube | 1 | 767.380 | 1.0000 | 1303 |
| 768 | Decaps | cube | 2 | 773.680 | 0.9919 | 2585 |
| 768 | Decaps | cube | 20 | 837.660 | 0.9161 | 23876 |
| 1024 | Decaps | aiv | 1 | 1615.300 | 1.0000 | 619 |
| 1024 | Decaps | aiv | 2 | 1619.200 | 0.9976 | 1235 |
| 1024 | Decaps | aiv | 40 | 1626.180 | 0.9933 | 24598 |
| 1024 | Decaps | cube | 1 | 1062.940 | 1.0000 | 941 |
| 1024 | Decaps | cube | 2 | 1071.980 | 0.9916 | 1866 |
| 1024 | Decaps | cube | 20 | 1123.540 | 0.9461 | 17801 |

### 读图要点

- η 普遍 **0.85–0.99** → 满核多实例模型成立（非串行×N）
- 单实例 N=1 ΣTD 与 **B2/B2s** Ops12 同量级（偏差通常 <3%）
- 09-25 仅测过 1024 KeyGen 满核；本表扩至 **三算子 × 三参数 × 双路线**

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