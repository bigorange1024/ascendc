# 2026-09-29 · DSA Wire V2 NPU + KEM 全算子满核（aiv+cube）全量结果

**机**：GitCode CANNLab · Ascend910B3 · `ASCEND_DEVICE_ID=0`  
**口径**：正确性 = `run.sh -r npu` / ACVP·liboqs PASS；性能 = lean `msprof` **Σ Task Duration (µs)**；吞吐 `ops/s = round(N / (ΣTD×10⁻⁶))`（**个位整数**）；**禁** host wall  
**纪律**：bundle sync · 禁 pull · 测完 `NO_KEEPALIVE` · tip 含 `91adee17` / 文档收口本纪要

---

## 0. 一览（结案）

| 线 | 范围 | 结果 |
|----|------|------|
| ML-DSA-87 | KeyGen GM + Sign aiv/scalar | **全 PASS**（标量+向量并表） |
| ML-KEM KeyGen | 512/768/1024 × aiv+cube · N∈{1,2,满核} | **全 PASS** |
| ML-KEM Encaps | 512/768/1024 × aiv+cube · 同上 | **全 PASS** |
| ML-KEM Decaps | 512/768/1024 × aiv+cube · 同上 | **全 PASS** |

stamp：
- DSA SV：`dsa87_scalar_vector_npu_20260929T092557Z`（本地 `/opt/cursor/artifacts/dsa87_scalar_vector_npu_20260929T092557Z/`）
- KEM KeyGen+AE aiv：`kem_fullchip_all_20260929T085540Z`
- KEM AE cube：`kem_fullchip_all_20260929T094826Z`（本地 `…/kem_fullchip_ae_cube_20260929T094826Z/`）

---

## 1. ML-DSA-87 NPU（标量 vs 向量）

脚本：`scripts/cannlab/dsa87_scalar_vector_npu_ab.sh` · 作业 `str_dsa_sv_20260929_092530`

| 探针 | 路径 | ACVP | ΣTD (µs) | ops/s（N=1） |
|------|------|------|----------|--------------|
| KeyGen GM | Gather 向量（设备无标量 NTT 开关） | PASS tc0 | **2134.580** | **468** |
| Sign | `SIGN_NTT=aiv` Wire V2 | PASS tg12 tc166 | **3113.700** | **321** |
| Sign | `SIGN_NTT=scalar` S3 | PASS tg12 tc166 | **3595.520** | **278** |

- Sign **scalar/aiv ≈ 1.155×**（向量更快）
- 早先仅向量复测 `dsa87_wire_v2_npu_20260929T083344Z`：KeyGen **2136.080** / Sign_aiv **3119.080**（与本次 aiv 同量级）
- SIM 对照（非 NPU）：KeyGen Wire V1 tick **4406339**；Sign Wire V2 **6550017**（vs scalar S3 **7717167**）

---

## 2. ML-KEM 满核 · 满核点总表（个位 ops/s）

aiv 满核 **N=40**；cube 满核 **N=20**。η = T(1)/T(N)。

### 2.1 KeyGen

| 参数 | 路线 | N | ΣTD (µs) | η | **ops/s** |
|------|------|---|----------|---|-----------|
| 512 | aiv | 40 | 281.700 | 0.9673 | **141995** |
| 512 | cube | 20 | 288.760 | 0.8915 | **69262** |
| 768 | aiv | 40 | 513.720 | 0.9765 | **77863** |
| 768 | cube | 20 | 466.940 | 0.9260 | **42832** |
| 1024 | aiv | 40 | 850.300 | 0.9882 | **47042** |
| 1024 | cube | 20 | 706.560 | 0.9593 | **28306** |

### 2.2 Encaps

| 参数 | 路线 | N | ΣTD (µs) | η | **ops/s** |
|------|------|---|----------|---|-----------|
| 512 | aiv | 40 | 510.820 | 0.9798 | **78305** |
| 512 | cube | 20 | 319.660 | 0.8532 | **62566** |
| 768 | aiv | 40 | 833.640 | 0.9845 | **47982** |
| 768 | cube | 20 | 453.480 | 0.9174 | **44103** |
| 1024 | aiv | 40 | 1240.880 | 0.9906 | **32235** |
| 1024 | cube | 20 | 652.600 | 0.9430 | **30647** |

### 2.3 Decaps

| 参数 | 路线 | N | ΣTD (µs) | η | **ops/s** |
|------|------|---|----------|---|-----------|
| 512 | aiv | 40 | 729.800 | 0.9878 | **54810** |
| 512 | cube | 20 | 600.500 | 0.9010 | **33306** |
| 768 | aiv | 40 | 1118.040 | 0.9927 | **35777** |
| 768 | cube | 20 | 837.660 | 0.9161 | **23876** |
| 1024 | aiv | 40 | 1626.180 | 0.9933 | **24598** |
| 1024 | cube | 20 | 1123.540 | 0.9461 | **17801** |

**解读**：η 普遍 **0.85–0.99**；ops/s≈N/ΣTD，满核多实例模型成立。aiv/cube 核数不同（40 vs 20），**禁止**直接比绝对值当同核吞吐。

---

## 3. 全量明细（N=1/2/满核）

### 3.1 KeyGen + Encaps/Decaps aiv（stamp `…085540Z`）

见 `/opt/cursor/artifacts/kem_fullchip_all_20260929T085540Z/results_all_ops_int.tsv`（36 数据行 + header）。

摘要（个位 ops/s）：

```
param  op       route  N   ΣTD      η       ops/s
512    keygen   aiv    1   272.500  1.0000  3670
512    keygen   aiv    2   273.340  0.9969  7317
512    keygen   aiv   40   281.700  0.9673  141995
512    keygen   cube   1   257.440  1.0000  3884
512    keygen   cube   2   260.340  0.9889  7682
512    keygen   cube  20   288.760  0.8915  69262
768    keygen   aiv    1   501.640  1.0000  1993
768    keygen   aiv    2   503.100  0.9971  3975
768    keygen   aiv   40   513.720  0.9765  77863
768    keygen   cube   1   432.400  1.0000  2313
768    keygen   cube   2   435.460  0.9930  4593
768    keygen   cube  20   466.940  0.9260  42832
1024   keygen   aiv    1   840.260  1.0000  1190
1024   keygen   aiv    2   841.660  0.9983  2376
1024   keygen   aiv   40   850.300  0.9882  47042
1024   keygen   cube   1   677.780  1.0000  1475
1024   keygen   cube   2   679.460  0.9975  2944
1024   keygen   cube  20   706.560  0.9593  28306
512    encaps   aiv    1   500.480  1.0000  1998
512    encaps   aiv    2   498.820  1.0033  4009
512    encaps   aiv   40   510.820  0.9798  78305
768    encaps   aiv    1   820.680  1.0000  1219
768    encaps   aiv    2   820.500  1.0002  2438
768    encaps   aiv   40   833.640  0.9845  47982
1024   encaps   aiv    1  1229.200  1.0000  814
1024   encaps   aiv    2  1229.820  0.9995  1626
1024   encaps   aiv   40  1240.880  0.9906  32235
512    decaps   aiv    1   720.900  1.0000  1387
512    decaps   aiv    2   720.180  1.0010  2777
512    decaps   aiv   40   729.800  0.9878  54810
768    decaps   aiv    1  1109.900  1.0000  901
768    decaps   aiv    2  1108.920  1.0009  1804
768    decaps   aiv   40  1118.040  0.9927  35777
1024   decaps   aiv    1  1615.300  1.0000  619
1024   decaps   aiv    2  1619.200  0.9976  1235
1024   decaps   aiv   40  1626.180  0.9933  24598
```

### 3.2 Encaps/Decaps cube（stamp `…094826Z`）

见 `/opt/cursor/artifacts/kem_fullchip_ae_cube_20260929T094826Z/results_all_ops_int.tsv`。

```
param  op       route  N   ΣTD      η       ops/s
512    encaps   cube   1   272.740  1.0000  3666
512    encaps   cube   2   276.020  0.9881  7246
512    encaps   cube  20   319.660  0.8532  62566
768    encaps   cube   1   416.000  1.0000  2404
768    encaps   cube   2   418.500  0.9940  4779
768    encaps   cube  20   453.480  0.9174  44103
1024   encaps   cube   1   615.400  1.0000  1625
1024   encaps   cube   2   618.040  0.9957  3236
1024   encaps   cube  20   652.600  0.9430  30647
512    decaps   cube   1   541.080  1.0000  1848
512    decaps   cube   2   544.920  0.9930  3670
512    decaps   cube  20   600.500  0.9010  33306
768    decaps   cube   1   767.380  1.0000  1303
768    decaps   cube   2   773.680  0.9919  2585
768    decaps   cube  20   837.660  0.9161  23876
1024   decaps   cube   1  1062.940  1.0000  941
1024   decaps   cube   2  1071.980  0.9916  1866
1024   decaps   cube  20  1123.540  0.9461  17801
```

---

## 4. 探针 / 脚本（本波落地）

| 类 | 路径 |
|----|------|
| DSA SV | `scripts/cannlab/dsa87_scalar_vector_npu_ab.sh` · job `dsa-sv` |
| KEM 满核 | `kem_fullchip_all_params_taskdur.sh` · `OPS=keygen encaps decaps` · `ROUTES_AE=aiv cube` |
| AE cube 专测 | `sync_then_run_from_agent.sh fullchip-ae-cube` |
| aiv Encaps/Decaps MI | `probe-f203-aiv-multi-inst-kem-{encaps,decaps}[-k2|-k3]` |
| cube Encaps/Decaps MI | `probe-f203-cube-multi-inst-kem-{encaps,decaps}[-k2|-k3]` |

CPU `MULTI_INST=2`：上述 Encaps/Decaps 探针（aiv+cube × 三参数）本波均曾绿。

---

## 5. 文档 / 图谱刷新（同日）

- KB：`docs/notes/F204-ML-DSA-arith-vec-kb.md` · `docs/notes/ML-KEM-满卡多实例吞吐模型.md`
- RG：`docs/rg-mldsa87-sign-internal.yaml`（+ viz）
- CT：`docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml`
- 能力图：`docs/specs/capability-graph/graph.yaml` / `rg-capability-base.yaml`
- STATUS：DSA keygen/sign device；本纪要为权威全量表

---

## 6. 非目标 / 仍开

- 未升 Γ（retrospective）
- Encaps/Decaps cube vs aiv **不可**直接比满核 ops/s（核数不同）
- DSA KeyGen 设备侧无标量 NTT 开关（仅 Gather）
- PKE 满核、Sign 满核多实例：未测

---

## 7. Verify Device · 单核优化 SIM 全矩阵（V3c）

| 项 | 结果 |
|----|------|
| 默认 | `VERIFY_NTT=aiv` `VERIFY_EXP=baseline` · tick **5061929** |
| ADOPT | E1 Gather；E2 UseHint fuse（综合最优） |
| REJECT（e2e SIM） | E3 pw_v2b 5527864；E4 pw_v2a 5937990；E5 pack_w1 5183805；E6 chknorm 5116388；E7 ExpandA pre 6109336 |
| CT | `T-MLDSA-87-VERIFY` · Stop · V3c Reviewer PASS |
| 未跑 | NPU（V4）；不升 Γ / incubating/stable |
| 矩阵文 | `docs/notes/F204-ML-DSA-87-Verify_internal-单核优化SIM矩阵.md` |
