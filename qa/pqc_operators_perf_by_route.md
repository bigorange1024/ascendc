# PQC 算子性能 · 按路线分表

**定位**：每个实现路线 **一张表**；**各路线代码均保留**（stable + incubating shard **代码树**不删、不并线；**旧 incubating 表7已归档**，本文件 **§7** = stable `aiv-ntt-shard`）。  
**详细源表**：[`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md)（**只认 Ascend 910B3**）。  
**刷新**：2026-11-02 — CANNLab **910B3** 重测填满 §8；同日晚 **stable `aiv-ntt-shard`** §7 18/18；同日旧 incubating 表7 迁 daylog（[`2026-11-02-MLDSA-incubating-a-shard-表7归档.md`](2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)）；同日再将交付栏命名由「7s」改为 **§7 / 表7**；**禁止填 910B2**（作废对照见 [`2026-11-02-HiDevLab-910B2实测作废…`](2026-11/2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md) · 重测篇 [`2026-11-02-CANNLab-910B3重测-…`](2026-11/2026-11-02-CANNLab-910B3重测-F203204作废清单.md) · stable 篇见目录决策纪要文末）。  
**选型（2026-11-12 钉）**：ML-DSA **单用例主看 AIV**（先单 AIV，多核单用例辅助，Cube 作对照）；910B3 与 950PR 同结论 → [`2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)。

**怎么用**

| 用途 | 去哪 |
|------|------|
| ML-DSA 单用例「先看哪」 | **§3 AIV-NTT**（主）；§7 shard（辅）；§4 Cube（对照） |
| 找「跑哪棵树 / 开哪些 flag」 | 各节 **代码用例** |
| 比算子本体快慢（1-launch） | **ΣTD**（须 910B3） |
| 比多-launch / 预构造图端到端（掐 D2H） | **`T_pipe`**（须 910B3） |
| 全矩阵 / CPU↔NPU / Batch | 仍认 `_910B3.md` §3–§9 |

**平台铁律**

| 标记 | 含义 |
|------|------|
| **910B3** | **唯一**可写入本文件与 `_910B3.md` 的真机 SoC |
| 910B2 等 | 只进 daylog；**不算数、不入表** |
| **Ascend950PR 批处理** | **不入本文件各路线表**；见 [`ascend950-tests/PERF-950PR-2026-11-02.md`](../ascend950-tests/PERF-950PR-2026-11-02.md) · [`ascend950-tests/INDEX.md`](../ascend950-tests/INDEX.md)（batch `ops/s`，口径异于 ΣTD/`T_pipe`） |

**路线目录（8）**

| # | 路线 | 状态 | 主口径 |
|---|------|------|--------|
| 1 | [ML-KEM · AIV-NTT](#1-ml-kem--aiv-ntt-stable) | stable | ΣTD |
| 2 | [ML-KEM · Cube-NTT](#2-ml-kem--cube-ntt-stable) | stable | ΣTD |
| 3 | [ML-DSA · AIV-NTT](#3-ml-dsa--aiv-ntt-stable) | stable · **单用例主路径** | ΣTD |
| 4 | [ML-DSA · Cube-NTT](#4-ml-dsa--cube-ntt-stable) | stable · **对照组** | ΣTD |
| 5 | [SLH-DSA · SHAKE](#5-slh-dsa--shake-stable) | stable | 现行多核=`T_pipe`；单核=ΣTD |
| 6 | [SLH-DSA · SHA2](#6-slh-dsa--sha2-stable) | stable | 同上 |
| 7 | [ML-DSA · aiv-ntt-shard](#7-ml-dsa--aiv-ntt-shard-stable) | **stable** | `T_pipe`（推荐 N=16；**DSA 分片唯一交付栏**） |
| 8 | [ML-KEM · Â 分片](#8-ml-kem--â-分片-incubating) | incubating | `T_pipe`（**不宜默认开**） |

> **旧 incubating 表7已归档** → [`2026-11-02-MLDSA-incubating-a-shard-表7归档.md`](2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)；本文件 **§7 / 表7** = stable `aiv-ntt-shard`（勿把归档 incubating 数写回本栏）。

---

## 1. ML-KEM · AIV-NTT（stable）

**代码用例**（`MULTI_INST=1` · **无** `KEM_*_A_SHARD`）

| 参数 | KeyGen / Encaps / Decaps（KEM） | PKE KeyGen / Encrypt / Decrypt |
|------|--------------------------------|--------------------------------|
| 512 | `examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-{keygen,encaps,decaps}-aiv-ntt-k2` | `…/stable-fips203-mlkem-pke-{keygen,encrypt,decrypt}-aiv-ntt-k2` |
| 768 | `…/ml-kem-768/aiv-ntt/…-k3` | 同左 · `-k3` |
| 1024 | `…/ml-kem-1024/aiv-ntt/…-k4` | 同左 · `-k4` |

**表 1 · 真机单实例（910B3 · ΣTD 主栏 · 2026-10-26/28）**

> 吞吐 = `round(10⁶/ΣTD)`。T_io 旁列见 `_910B3.md` §3。

| 参数组 | 算子 | ΣTD（µs） | 吞吐（op/s） |
|--------|------|----------:|-------------:|
| 512 | PKE KeyGen | 247.7 | 4037 |
| 512 | PKE Encrypt | 482.5 | 2073 |
| 512 | PKE Decrypt | 195.8 | 5108 |
| 512 | KEM KeyGen | 274.2 | 3647 |
| 512 | KEM Encaps | 497.9 | 2008 |
| 512 | KEM Decaps | 719.8 | 1389 |
| 768 | PKE KeyGen | 463.9 | 2156 |
| 768 | PKE Encrypt | 791.7 | 1263 |
| 768 | PKE Decrypt | 251.9 | 3970 |
| 768 | KEM KeyGen | 502.3 | 1991 |
| 768 | KEM Encaps | 821.9 | 1217 |
| 768 | KEM Decaps | 1111.9 | 899 |
| 1024 | PKE KeyGen | 778.3 | 1285 |
| 1024 | PKE Encrypt | 1204.9 | 830 |
| 1024 | PKE Decrypt | 320.7 | 3118 |
| 1024 | KEM KeyGen | 841.8 | 1188 |
| 1024 | KEM Encaps | 1240.8 | 806 |
| 1024 | KEM Decaps | 1612.2 | 620 |

**满核（N=40 · 每 AIV 1 份）**：见 `_910B3.md` §4 AIV 行；η≈0.95–0.99。

---

## 2. ML-KEM · Cube-NTT（stable）

**代码用例**（`MULTI_INST=1` · **无** Â 分片）

| 参数 | KeyGen / Encaps / Decaps（KEM） | PKE |
|------|--------------------------------|-----|
| 512 | `examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-{keygen,encaps,decaps}-cube-ntt-k2` | `…/pke-*-cube-ntt-k2` |
| 768 | `…/ml-kem-768/cube-ntt/…-k3` | `…-k3` |
| 1024 | `…/ml-kem-1024/cube-ntt/…-k4` | `…-k4` |

**表 2 · 真机单实例（910B3 · ΣTD 主栏）**

| 参数组 | 算子 | ΣTD（µs） | 吞吐（op/s） |
|--------|------|----------:|-------------:|
| 512 | PKE KeyGen | 206.9 | 4833 |
| 512 | PKE Encrypt | 255.6 | 3913 |
| 512 | PKE Decrypt | 258.8 | 3863 |
| 512 | KEM KeyGen | 261.0 | 3831 |
| 512 | KEM Encaps | 273.4 | 3658 |
| 512 | KEM Decaps | 544.8 | 1836 |
| 768 | PKE KeyGen | 359.1 | 2785 |
| 768 | PKE Encrypt | 391.9 | 2552 |
| 768 | PKE Decrypt | 354.3 | 2822 |
| 768 | KEM KeyGen | 438.0 | 2283 |
| 768 | KEM Encaps | 421.1 | 2375 |
| 768 | KEM Decaps | 784.5 | 1275 |
| 1024 | PKE KeyGen | 584.5 | 1711 |
| 1024 | PKE Encrypt | 569.2 | 1757 |
| 1024 | PKE Decrypt | 455.4 | 2196 |
| 1024 | KEM KeyGen | 684.8 | 1460 |
| 1024 | KEM Encaps | 607.0 | 1647 |
| 1024 | KEM Decaps | 1084.5 | 922 |

读数：多数 Encrypt/Encaps/Decaps **Cube 快于 AIV**；Decrypt 常 AIV 更快。满核 N=20 见 `_910B3.md` §4（Cube KeyGen lean 已于 2026-11-02 盖章）。

---

## 3. ML-DSA · AIV-NTT（stable）

> **单用例主路径**（2026-11-12）：先看本表 MI=1；满核每核单用例 / shard 见 §7 作辅助。Cube 见 §4 对照。

**代码用例**（`MULTI_INST=1` · **无** `DSA_*_SHARD`）

路径：`examples/stable/ml-dsa/ml-dsa-{44,65,87}/aiv-ntt/stable-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-{ps}`

**表 3 · 真机单实例（910B3 · ΣTD 主栏）**

| 参数组 | 算子 | ΣTD（µs） | 吞吐（op/s） |
|--------|------|----------:|-------------:|
| 44 | KeyGen | 777.0 | 1287 |
| 44 | Sign | 3198.8 | 313 |
| 44 | Verify | 974.9 | 1026 |
| 65 | KeyGen | 1334.8 | 749 |
| 65 | Sign | 2078.8 | 481 |
| 65 | Verify | 1579.2 | 633 |
| 87 | KeyGen | 2177.6 | 459 |
| 87 | Sign | 3096.3 | 323 |
| 87 | Verify | 2382.6 | 420 |

**满核（N=40）**：`_910B3.md` §6 AIV；η≈0.99。

---

## 4. ML-DSA · Cube-NTT（stable）

> **对照组**（2026-11-12）：代码与表保留；**不作** ML-DSA 单用例默认实现。主路径回 §3。

**代码用例**（`MULTI_INST=1`）

路径：`examples/stable/ml-dsa/ml-dsa-{44,65,87}/cube-ntt/stable-fips204-mldsa-{keygen,sign,verify}-cube-ntt-{ps}`

**表 4 · 真机单实例（910B3 · ΣTD 主栏）**

| 参数组 | 算子 | ΣTD（µs） | 吞吐（op/s） |
|--------|------|----------:|-------------:|
| 44 | KeyGen | 874.3 | 1144 |
| 44 | Sign | **3232.4** | **309** |
| 44 | Verify | **1221.8** | **818** |
| 65 | KeyGen | 1438.6 | 695 |
| 65 | Sign | **2398.5** | **417** |
| 65 | Verify | **1956.2** | **511** |
| 87 | KeyGen | 2226.5 | 449 |
| 87 | Sign | **3778.8** | **265** |
| 87 | Verify | **2840.1** | **352** |

读数：Sign/Verify 为 **2026-11-11 设备 ExpandA** 重测（旧 Host-Â 数字作废）；KeyGen 仍 2026-10。  
**单核对比表3 AIV**：ExpandA 计入墙后，Cube Sign/Verify **全面慢于** 同参数 AIV（44 Sign 仅慢 ~1%；Verify / 65·87 Sign 约慢 **15%–48%**）。旧表「Cube 多数更快」是 Host-Â 捷径假象。满核 N=20 见 `_910B3.md` §6 Cube。**禁止**横比 AIV/Cube 满核 op/s（核数不同）。

---

## 5. SLH-DSA · SHAKE（stable）

**代码用例**（同树 · 按 flag 选形态）

路径：`examples/stable/slh-dsa/shake/slh-dsa-shake-{128,192,256}{f,s}/aiv/stable-fips205-slhdsa-{keygen,sign,verify}-aiv-{param}`

| 形态 | 开关 | 主口径 |
|------|------|--------|
| 单核 / 模型② 1-launch | `MULTI_INST=1`（或 N）· **无** `SLH_*_SHARD` | **ΣTD** |
| **现行多核**（推荐发布） | `SLH_*_SHARD=1` · `MULTI_INST=35` · `SLH_GRAPH_ORCH=1`（默认开） | **`T_pipe`** |

**表 5 · 实验最终结果（910B3 · 表 9 SHAKE 行 · 2026-10-29）**

> 单核 = 1-launch ΣTD；图 = 预构造图 `T_pipe`（stamp `f205_tpipe_full_20261029T040054Z`）。CPU = portable `gcc -O3`。

| 参数 | 算子 | CPU（µs） | 单核 ΣTD（µs） | 预构造图 `T_pipe`（µs） | CPU / NPU |
|------|------|----------:|---------------:|------------------------:|----------:|
| 128f | keygen | 1414.9 | 14518 | **1386** | 1.02× |
| 128f | sign | 33149.0 | 351798 | **86390** | 0.38× |
| 128f | verify | 1908.3 | 22254 | **4571** | 0.42× |
| 192f | keygen | 2076.1 | 24719 | **2112** | 0.98× |
| 192f | sign | 54064.4 | 647239 | **202799** | 0.27× |
| 192f | verify | 2919.4 | 35714 | **6782** | 0.43× |
| 256f | keygen | 5535.3 | 67670 | **4241** | 1.31× |
| 256f | sign | 112726.6 | 1364817 | **362613** | 0.31× |
| 256f | verify | 2955.1 | 38096 | **7067** | 0.42× |
| 128s | keygen | 90315.6 | 929509 | **46640** | 1.94× |
| 128s | sign | 689775.9 | 7233129 | **1015227** | 0.68× |
| 128s | verify | 680.1 | 7850 | **2496** | 0.27× |
| 192s | keygen | 132217.4 | 1579703 | **91504** | 1.44× |
| 192s | sign | 1214434.8 | 14383327 | **4055088** | 0.30× |
| 192s | verify | 974.9 | 11916 | **3519** | 0.28× |
| 256s | keygen | 87975.6 | 1082591 | **58037** | 1.52× |
| 256s | sign | 1089265.5 | 13120984 | **5051390** | 0.22× |
| 256s | verify | 1468.2 | 18827 | **4462** | 0.33× |

满核 1-launch / Batch / CPU↔NPU：`_910B3.md` §7。

---

## 6. SLH-DSA · SHA2（stable）

**代码用例**（同树 flag 语义同 SHAKE）

路径：`examples/stable/slh-dsa/sha2/slh-dsa-sha2-{128,192,256}{f,s}/aiv/stable-fips205-slhdsa-{keygen,sign,verify}-aiv-{param}`

**表 6 · 实验最终结果（910B3 · 表 9 SHA2 行）**

| 参数 | 算子 | CPU（µs） | 单核 ΣTD（µs） | 预构造图 `T_pipe`（µs） | CPU / NPU |
|------|------|----------:|---------------:|------------------------:|----------:|
| 128f | keygen | 826.2 | 12987 | **1374** | 0.60× |
| 128f | sign | 19584.4 | 318189 | **72321** | 0.27× |
| 128f | verify | 1180.2 | 19227 | **4857** | 0.24× |
| 192f | keygen | 1206.1 | 19446 | **1931** | 0.62× |
| 192f | sign | 31998.9 | 529179 | **167828** | 0.19× |
| 192f | verify | 1768.1 | 28688 | **7045** | 0.25× |
| 256f | keygen | 3256.0 | 52708 | **3890** | 0.84× |
| 256f | sign | 67148.1 | 1115048 | **295117** | 0.23× |
| 256f | verify | 1810.0 | 29971 | **7177** | 0.25× |
| 128s | keygen | 53944.2 | 829687 | **45193** | 1.19× |
| 128s | sign | 410086.1 | 6624172 | **874805** | 0.47× |
| 128s | verify | 404.8 | 6353 | **2555** | 0.16× |
| 192s | keygen | 77693.5 | 1242490 | **79449** | 0.98× |
| 192s | sign | 736210.0 | 11809309 | **3390256** | 0.22× |
| 192s | verify | 613.0 | 9935 | **3536** | 0.17× |
| 256s | keygen | 51986.4 | 843174 | **51223** | 1.01× |
| 256s | sign | 656549.0 | 10586757 | **4179921** | 0.16× |
| 256s | verify | 880.9 | 14993 | **4608** | 0.19× |

满核 / Batch / CPU↔NPU：`_910B3.md` §8。

---

## 7. ML-DSA · aiv-ntt-shard（stable）

> **DSA 分片唯一交付主栏**；相对单用例选型则为 **辅助**（先看 §3 单 AIV）。路径与 incubating **分树**（不并进既有 `aiv-ntt/`）。主口径 = **`T_pipe`**（多-launch）；推荐 **N=16**。  
> **表 7**：CANNLab **910B3** · 2026-11-02 · **18/18 PASS** · `SHARD_TREE=stable` · stamp `mldsa_shard_si_20261102T062402Z` · tip `4c54a3f5`。  
> 取证：[`/opt/cursor/artifacts/mldsa_stable_aiv_ntt_shard_910b3_20261102T062402Z/`](file:///opt/cursor/artifacts/mldsa_stable_aiv_ntt_shard_910b3_20261102T062402Z/) · 纪要 [`2026-11-02-MLDSA-stable多核单用例目录决策.md`](2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md) · 选型 [`2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)。  
> **旧 incubating 表7已归档** → [`2026-11-02-MLDSA-incubating-a-shard-表7归档.md`](2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)；两树数字接近属预期（同源晋级）。

**代码用例**

| 算子 | 路径 | 推荐 flag |
|------|------|-----------|
| KeyGen | `examples/stable/ml-dsa/ml-dsa-{44,65,87}/aiv-ntt-shard/stable-fips204-mldsa-keygen-aiv-ntt-{ps}-row-shard` | `DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 MULTI_INST=16` |
| Sign | `…/stable-fips204-mldsa-sign-aiv-ntt-{ps}-a-shard` | `DSA_SIGN_A_SHARD=1 MULTI_INST=16` |
| Verify | `…/stable-fips204-mldsa-verify-aiv-ntt-{ps}-a-shard` | `DSA_VERIFY_A_SHARD=1 MULTI_INST=16` |

跑法：`SHARD_TREE=stable bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard`（默认即 stable；对照 `SHARD_TREE=incubating`，数见归档 daylog）。

**表 7 · NPU `T_pipe` @ N=16（910B3 · stable · 2026-11-02）**

| 参数 | 算子 | launches | `T_pipe`（µs） | T_io（µs） | lean ΣTD（µs） |
|-----:|------|---------:|---------------:|-----------:|---------------:|
| 44 | KeyGen | 5 | **978** | 1027 | 260.8 |
| 65 | KeyGen | 5 | **994** | 1046 | 350.1 |
| 87 | KeyGen | 5 | **1094** | 1142 | 450.6 |
| 44 | Sign | 3 | **2873** | 2903 | 2285.4 |
| 65 | Sign | 3 | **2151** | 2180 | 1573.8 |
| 87 | Sign | 3 | **2682** | 2710 | 2113.6 |
| 44 | Verify | 3 | **1329** | 1366 | 724.4 |
| 65 | Verify | 3 | **1679** | 1710 | 1109.5 |
| 87 | Verify | 3 | **2045** | 2074 | 1457.8 |

**相对 base N=1（同树 flags=0）**

| 算子 | η_Tio（44/65/87） | η_ΣTD（设备） |
|------|------------------:|--------------:|
| KeyGen | 0.88 / 1.88 / 2.35× | 2.94 / 3.82 / 4.76× |
| Sign | 1.28 / 1.22 / 1.33× | 1.39 / 1.32 / 1.45× |
| Verify | 1.11 / 1.25 / 1.42× | 1.35 / 1.45 / 1.64× |

相对 **旧 incubating 表7**（[归档](2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)）：lean ΣTD 与 η 同量级；`T_pipe` 有小幅跑间差（勿横向「stable 更快/更慢」定论）。

---

## 8. ML-KEM · Â 分片（incubating）

> **保留** incubating 树；SIM 可行。主栏 = **`T_pipe`**；最优 N=`k²`。  
> **910B3 仍弱/零收益 → 不宜默认开**。取证同日 910B3 重测篇。

**代码用例**

| 算子 | 路径 | flag · N |
|------|------|----------|
| KeyGen | `examples/incubating/ml-kem/ml-kem-{512,768,1024}/aiv-ntt/exp-fips203-mlkem-kem-keygen-aiv-ntt-k{2,3,4}-a-shard` | `KEM_KEYGEN_A_SHARD=1` · N=4/9/16 |
| Encaps | `…/exp-fips203-mlkem-kem-encaps-aiv-ntt-k{2,3,4}-a-shard` | `KEM_ENCAPS_A_SHARD=1` · 同上 |
| Decaps | `…/exp-fips203-mlkem-kem-decaps-aiv-ntt-k{2,3,4}-a-shard` | `KEM_DECAPS_A_SHARD=1` · 同上 |

**表 8 · NPU `T_pipe` + lean ΣTD（910B3 · 2026-11-02 · 最优 N=k²）**

| 算子 | 参数 | N | launches | `T_pipe`（µs） | ΣTD（µs） | vs base T_io（旁注） |
|------|-----:|--:|---------:|---------------:|----------:|---------------------:|
| KeyGen | 512 | 4 | 3 | **817** | 244.9 | 0.99× |
| KeyGen | 768 | 9 | 3 | **995** | 399.8 | 1.07× |
| KeyGen | 1024 | 16 | 3 | **1145** | 620.1 | 1.25× |
| Encaps | 512 | 4 | 3 | **1050** | 472.0 | 1.00× |
| Encaps | 768 | 9 | 3 | **1258** | 707.1 | 1.16× |
| Encaps | 1024 | 16 | 3 | **1698** | 1019.8 | 1.08× |
| Decaps | 512 | 4 | 3 | **1273** | 696.5 | 0.99× |
| Decaps | 768 | 9 | 3 | **1597** | 1003.3 | 1.05× |
| Decaps | 1024 | 16 | 3 | **1958** | 1398.1 | 1.09× |

---

## 读数约定（摘）

1. **stable KEM/DSA**：1-launch → 主栏 **ΣTD**；AIV 与 Cube **分表**，满核勿横比 op/s。  
2. **SLH**：现行默认多核图 → 主栏 **`T_pipe`**；1-launch 无 shard → **ΣTD**。  
3. **DSA shard**：**仅 §7**（stable `aiv-ntt-shard`）为 by-route 交付主栏；**旧 incubating 表7已归档** → [daylog](2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)。910B3 有正收益（尤其 KeyGen）；主栏 **`T_pipe`@16**。  
4. **KEM Â**：代码保留；910B3 仍弱 → **不宜默认开**。  
5. **任何非 910B3 真机数** → 只进 daylog，**禁止**写入本文件或 `_910B3.md`。
