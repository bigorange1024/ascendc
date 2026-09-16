# 活跃用例指标一览（SIM tick · NPU Task Duration）

| 项 | 内容 |
|----|------|
| **刷新** | **2026-09-16**（Ops12 6×2 迁入 incubating；CPU 全绿；Encrypt cann/aiv SIM 抽测） |
| **范围** | **仅活跃路径**：`graph-tests/` 现行 FIXED、`examples/incubating/` 现存 `exp-*`、`ascendc-tests/` 本层玩具（`ml-kem/` 与 hang `fix-*` 已迁 `history/`） |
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

### cann-ntt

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

> `examples/stable/` 现为空壳；六算子交付以本表 Ops12 为准。迁出路径见 `examples/{history,frozen}/`，**不再**登记于此。

---


## A2. examples/incubating（现存预研）

> 路径根：[`examples/incubating/ml-kem/ml-kem-1024/`](../examples/incubating/ml-kem/ml-kem-1024/INDEX.md)。  
> 768/512 incubating 已迁 history·frozen。  
> **Ops12 6×2 全链**已迁入 incubating，并按路线分目录 `cann-ntt/` / `aiv-ntt/`（2026-09-16）：CPU 全绿；Encrypt cann/aiv 已抽测 SIM。

### A2a. Ops12 全链 incubating（CPU 2026-09-16；SIM 抽测）

| 目录 | SIM tick | 备注 | 来源 |
|------|----------|------|------|
| [`exp-fips203-mlkem-pke-encrypt-cann-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/cann-ntt/exp-fips203-mlkem-pke-encrypt-cann-ntt-k4/) | **1004940** | CPU✓ SIM✓ | STATUS 2026-09-16 |
| [`exp-fips203-mlkem-pke-encrypt-aiv-ntt-k4`](../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-pke-encrypt-aiv-ntt-k4/) | **1885307** | CPU✓ SIM✓ | STATUS 2026-09-16 |
| 其余 10× Ops12 incubating | *pending* | CPU✓；tick 暂见 A1 Ops12 对照 | cpu_summary |

日志：[`artifacts/ops12-incubating-20260916/`](artifacts/ops12-incubating-20260916/)

### A2b. 积木

| 目录 | SIM tick | 备注 | 来源 |
|------|----------|------|------|
| [`exp-fips203-mlkem-ntt-cann-mix-k4`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-ntt-cann-mix-k4/) | **11032** | MIX Cube cann-ntt；bench=4 | STATUS 2026-09-16 |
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
| **刷新** | **2026-09-14**（Ops12 双路线 1-launch ×12） |
| **平台** | Ascend910B3 真机；lean msprof `op_summary`（Σ Task Duration） |
| **口径** | 各 kernel **Task Duration** 求和（µs）= 算子端到端设备计算；**禁止**用 host `[wall_sec]` |
| **来源** | [`2026-09-14-ops12-npu30-task-duration.md`](2026-09/2026-09-14-ops12-npu30-task-duration.md) · [`artifacts/ops12-npu30-20260914T061321Z/`](artifacts/ops12-npu30-20260914T061321Z/) |
| **驱动** | `scripts/cannlab/ops12_npu30_taskdur.sh` |
| **不含** | 旧 launch-reduce RB-*（已迁 `graph-tests/{history,frozen}/`） |

## B1. Ops12 · 双路线 1-launch（★现行）

> `SKIP_BUILD=1` `RUN_ROUNDS=30` + 每算子 1× lean msprof。正确性 **12/12 PASS**；**hang=0**；Host launch=1。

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
- cann 上 KeyGen≈Encrypt → **KEM KeyGen > Encaps**；aiv 上 Encrypt≪贵 → **Encaps ≫ KEM KeyGen**。

### 采集命令

```bash
bash scripts/cannlab/ops12_npu30_taskdur.sh
# SIM 矩阵：bash scripts/ops12_sim_matrix.sh
```
