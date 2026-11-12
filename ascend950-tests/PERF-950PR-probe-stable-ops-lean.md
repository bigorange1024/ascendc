# Ascend950PR · probe-stable-ops-950 性能表（lean msprof）

**平台**：Ascend950PR_9599 · CANN 9.1 · HiDevLab `100.107.12.124`  
**树**：[`probe-stable-ops-950/`](probe-stable-ops-950/)（自研 stable 算子 950 适配；**不是**批处理 `ops/s` 表）  
**口径**（对齐 910B3）：
- **1-launch / 满核每核单用例**：主栏 = **ΣTD**（msprof Task Duration 求和）
- **DSA aiv-ntt-shard / SLH SHARD+图**：主栏 = **T_pipe**（多 Host-launch 流水墙钟）
- **T_io**：Host 端到端旁注；禁止用 Host wall 填主栏；禁止与批处理 `ops/s` 混表

**核数（重要）**

| 项 | 本表实测 | 950PR 真机拓扑 | 说明 |
|---|---:|---:|---|
| AI Core（AIC） | — | **28** | 见 [`STRUCTURE.md`](STRUCTURE.md) §5 |
| AIV（Vector） | 满核档 **N=40** | **56**（28×2） | 本表满核档沿用 910B3 默认，只吃满约 **71%** AIV |
| Cube（AIC 组） | Sign/Verify 满核 **N=28**；KeyGen 仍 **N=20** | **28** | SV 已真满核；KeyGen 待刷 |
| DSA aiv-ntt-shard | **N=16** | 设计分片宽（非吃满卡） | 与 910 交付栏一致，**不算**满核误用 |
| SLH SHARD+图 | **N=35** | 应对齐 ≤56 | 本表仍为 910 习惯值，未吃满 56 AIV |

> §2/§7 与 §4 AIV/KeyGen 仍多为 910 核数档（AIV N=40、Cube KeyGen N=20、SLH N=35），**不是** 950 真满核。脚本默认已是 `FULLCHIP_AIV_N=56` / `FULLCHIP_CUBE_N=28` / `SLH_SHARD_N=56`。**Cube Sign/Verify §4 已按 N=28 刷**；其余满核行待重测换表。

> **Cube Sign/Verify（§3/§4）**：已按设备 ExpandA 重测刷表（stamp `20261111T111507Z` · HiDevLab 950PR · `dsa-cube-sv`；reject×3 PASS）。满核 Cube 行改为 **N=28**（真 AIC 数）。AIV / KeyGen 本波未动。  
> **选型（2026-11-12）**：ML-DSA 单用例 **主看 AIV**（先 MI=1，多核单用例/shard 辅助；Cube 作对照）。与 910B3 同结论 → [`qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](../qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)。

**vs 910B3（ΣTD，同 N / 同口径；ratio = 950/910，>1 更慢）**

| 子集 | 中位 ratio | 读数 |
|---|---:|---|
| ML-KEM/PKE · MI=1（36 行） | **0.99** | 多数持平；Cube Decrypt 约 **0.78–0.82**（950 更快） |
| ML-DSA · MI=1（18 行） | **~1.1+** | AIV/KeyGen 旧比约慢 5–15%；**Cube SV 含 ExpandA 后相对 910 亦升高**（见 §3 注） |
| ML-KEM fullchip @N=40/20（18 行 KEM） | **0.95** | 同欠填核数下 ΣTD 略好或持平 |
| ML-DSA fullchip @N=40/20（18 行） | **1.05** | 约慢 **5%** |
| SLH-DSA · MI=1（对拍 910 AIV 行） | **~1.04** | SHAKE 约慢 **8–14%**；SHA2 近 1.0 |

单实例时延大体同级；本表满核 **吞吐不可当 950 整卡峰值**（相对真满核理论头寸约 **×1.4**，前提 ΣTD 随 N 近似平坦）。

**列含义（各表表头已写全；此处总览）**

| 列名关键词 | 含义 |
|---|---|
| 算法族 | `kem` / `dsa` / `slh-shake` / `slh-sha2` / `*-shard` |
| 实现路径 | `aiv` / `cube` / `aiv-shard` |
| 参数集 | KEM 512→768→1024；DSA 44→65→87；SLH 128f→192f→256f→128s→192s→256s |
| 算子 | keygen / encaps / decaps / sign / verify 等 |
| 并行实例数 N 或 分片核数 N | `MULTI_INST`；1-launch 满核为每核 1 份，shard 为分片核数 |
| 主口径 ΣTD | msprof Task Duration 求和（µs） |
| 主口径 T_pipe | 多 launch 流水墙钟（µs） |
| 旁注 T_io | Host 测得端到端（µs） |
| 旁注 ΣTD | shard 表旁注；无 PROF 为 — |
| 吞吐 ops/s | `N / (主口径µs × 1e-6)` |
| 加速比 η | `ΣTD(N=1) / ΣTD(N)`；满核档本表填 — |


**行排序（对齐 910B3 / by-route）**

- **ML-KEM**：实现路径 aiv→cube · 参数集 512→768→1024 · 算子 pke-keygen→pke-encrypt→pke-decrypt→kem-keygen→kem-encaps→kem-decaps
- **ML-DSA / DSA-shard**：实现路径 aiv→cube（shard 仅 aiv）· 参数集 44→65→87 · 算子 keygen→sign→verify
- **SLH-DSA**：哈希 shake→sha2 · 参数集 128f→192f→256f→128s→192s→256s · 算子 keygen→sign→verify

**测量 stamp**

| 表中章节范围 | 测量 stamp | 覆盖用例数 |
|---|---|---:|
| §1–4、§6–7（1-launch / fullchip） | `perf-lean-20261105T205059Z` | 180 行（KEM+DSA+SLH 非 shard） |
| §5 DSA aiv-ntt-shard | `perf-lean-shard-verify-20261106T035617Z` | **9/9**（`REQUIRE_VERIFY=1`） |
| §8 SLH SHARD+图 | `perf-lean-slh-shard-verify-20261106T040105Z` | **36/36** |

**覆盖**：全矩阵曾 **225/225 PASS**；§5/§8 已用门禁重测刷新。DSA 跨 launch GM：`3adcc3de` / `cd5904c7`。

**原始 TSV**：[`perf-lean-20261105T205059Z.tsv`](probe-stable-ops-950/results/perf-lean-20261105T205059Z.tsv) · [`perf-lean-shard-verify-20261106T035617Z.tsv`](probe-stable-ops-950/results/perf-lean-shard-verify-20261106T035617Z.tsv) · [`perf-lean-slh-shard-verify-20261106T040105Z.tsv`](probe-stable-ops-950/results/perf-lean-slh-shard-verify-20261106T040105Z.tsv)


## 1. ML-KEM / PKE · MI=1（ΣTD）

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| kem | aiv | 512 | pke-keygen | 1 | 249.87 | 639.00 | 4002 | 1.000 |
| kem | aiv | 512 | pke-encrypt | 1 | 512.31 | 959.00 | 1952 | 1.000 |
| kem | aiv | 512 | pke-decrypt | 1 | 222.28 | 622.00 | 4499 | 1.000 |
| kem | aiv | 512 | kem-keygen | 1 | 287.29 | 739.00 | 3481 | 1.000 |
| kem | aiv | 512 | kem-encaps | 1 | 533.69 | 910.00 | 1874 | 1.000 |
| kem | aiv | 512 | kem-decaps | 1 | 722.71 | 1116.0 | 1384 | 1.000 |
| kem | aiv | 768 | pke-keygen | 1 | 447.73 | 820.00 | 2233 | 1.000 |
| kem | aiv | 768 | pke-encrypt | 1 | 801.87 | 1256.0 | 1247 | 1.000 |
| kem | aiv | 768 | pke-decrypt | 1 | 264.08 | 693.00 | 3787 | 1.000 |
| kem | aiv | 768 | kem-keygen | 1 | 505.61 | 1038.0 | 1978 | 1.000 |
| kem | aiv | 768 | kem-encaps | 1 | 835.54 | 1225.0 | 1197 | 1.000 |
| kem | aiv | 768 | kem-decaps | 1 | 1076.0 | 1516.0 | 929 | 1.000 |
| kem | aiv | 1024 | pke-keygen | 1 | 742.41 | 1328.0 | 1347 | 1.000 |
| kem | aiv | 1024 | pke-encrypt | 1 | 1173.4 | 1594.0 | 852 | 1.000 |
| kem | aiv | 1024 | pke-decrypt | 1 | 319.47 | 734.00 | 3130 | 1.000 |
| kem | aiv | 1024 | kem-keygen | 1 | 806.94 | 1256.0 | 1239 | 1.000 |
| kem | aiv | 1024 | kem-encaps | 1 | 1210.8 | 1707.0 | 826 | 1.000 |
| kem | aiv | 1024 | kem-decaps | 1 | 1542.6 | 2061.0 | 648 | 1.000 |
| kem | cube | 512 | pke-keygen | 1 | 202.63 | 681.00 | 4935 | 1.000 |
| kem | cube | 512 | pke-encrypt | 1 | 241.38 | 666.00 | 4143 | 1.000 |
| kem | cube | 512 | pke-decrypt | 1 | 211.23 | 710.00 | 4734 | 1.000 |
| kem | cube | 512 | kem-keygen | 1 | 258.12 | 746.00 | 3874 | 1.000 |
| kem | cube | 512 | kem-encaps | 1 | 272.55 | 744.00 | 3669 | 1.000 |
| kem | cube | 512 | kem-decaps | 1 | 489.10 | 1215.0 | 2045 | 1.000 |
| kem | cube | 768 | pke-keygen | 1 | 355.46 | 881.00 | 2813 | 1.000 |
| kem | cube | 768 | pke-encrypt | 1 | 390.93 | 856.00 | 2558 | 1.000 |
| kem | cube | 768 | pke-decrypt | 1 | 280.38 | 818.00 | 3567 | 1.000 |
| kem | cube | 768 | kem-keygen | 1 | 435.46 | 963.00 | 2296 | 1.000 |
| kem | cube | 768 | kem-encaps | 1 | 420.35 | 835.00 | 2379 | 1.000 |
| kem | cube | 768 | kem-decaps | 1 | 713.95 | 1143.0 | 1401 | 1.000 |
| kem | cube | 1024 | pke-keygen | 1 | 575.49 | 1115.0 | 1738 | 1.000 |
| kem | cube | 1024 | pke-encrypt | 1 | 585.60 | 1088.0 | 1708 | 1.000 |
| kem | cube | 1024 | pke-decrypt | 1 | 355.34 | 719.00 | 2814 | 1.000 |
| kem | cube | 1024 | kem-keygen | 1 | 691.28 | 1152.0 | 1447 | 1.000 |
| kem | cube | 1024 | kem-encaps | 1 | 626.07 | 1061.0 | 1597 | 1.000 |
| kem | cube | 1024 | kem-decaps | 1 | 995.99 | 1476.0 | 1004 | 1.000 |

## 2. ML-KEM / PKE · 多实例（ΣTD · **N=40/20，非 950 真满核**）

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| kem | aiv | 512 | pke-keygen | 40 | 249.90 | 652.00 | 160064 | — |
| kem | aiv | 512 | pke-encrypt | 40 | 512.88 | 986.00 | 77991 | — |
| kem | aiv | 512 | pke-decrypt | 40 | 221.90 | 593.00 | 180263 | — |
| kem | aiv | 512 | kem-keygen | 40 | 290.15 | 837.00 | 137858 | — |
| kem | aiv | 512 | kem-encaps | 40 | 537.49 | 965.00 | 74420 | — |
| kem | aiv | 512 | kem-decaps | 40 | 725.49 | 1180.0 | 55135 | — |
| kem | aiv | 768 | pke-keygen | 40 | 448.45 | 881.00 | 89196 | — |
| kem | aiv | 768 | pke-encrypt | 40 | 802.85 | 1249.0 | 49823 | — |
| kem | aiv | 768 | pke-decrypt | 40 | 264.40 | 790.00 | 151288 | — |
| kem | aiv | 768 | kem-keygen | 40 | 509.34 | 987.00 | 78533 | — |
| kem | aiv | 768 | kem-encaps | 40 | 839.26 | 1328.0 | 47661 | — |
| kem | aiv | 768 | kem-decaps | 40 | 1079.3 | 1499.0 | 37060 | — |
| kem | aiv | 1024 | pke-keygen | 40 | 743.88 | 1933.0 | 53772 | — |
| kem | aiv | 1024 | pke-encrypt | 40 | 1173.5 | 1659.0 | 34087 | — |
| kem | aiv | 1024 | pke-decrypt | 40 | 319.55 | 812.00 | 125176 | — |
| kem | aiv | 1024 | kem-keygen | 40 | 812.37 | 1249.0 | 49238 | — |
| kem | aiv | 1024 | kem-encaps | 40 | 1215.4 | 1741.0 | 32910 | — |
| kem | aiv | 1024 | kem-decaps | 40 | 1543.1 | 1897.0 | 25922 | — |
| kem | cube | 512 | pke-keygen | 20 | 201.88 | 571.00 | 99070 | — |
| kem | cube | 512 | pke-encrypt | 20 | 242.24 | 771.00 | 82561 | — |
| kem | cube | 512 | pke-decrypt | 20 | 211.98 | 564.00 | 94347 | — |
| kem | cube | 512 | kem-keygen | 20 | 263.98 | 635.00 | 75765 | — |
| kem | cube | 512 | kem-encaps | 20 | 273.53 | 883.00 | 73118 | — |
| kem | cube | 512 | kem-decaps | 20 | 491.81 | 939.00 | 40666 | — |
| kem | cube | 768 | pke-keygen | 20 | 355.24 | 727.00 | 56301 | — |
| kem | cube | 768 | pke-encrypt | 20 | 392.47 | 859.00 | 50959 | — |
| kem | cube | 768 | pke-decrypt | 20 | 280.81 | 750.00 | 71223 | — |
| kem | cube | 768 | kem-keygen | 20 | 439.08 | 870.00 | 45550 | — |
| kem | cube | 768 | kem-encaps | 20 | 421.88 | 853.00 | 47407 | — |
| kem | cube | 768 | kem-decaps | 20 | 715.99 | 1148.0 | 27933 | — |
| kem | cube | 1024 | pke-keygen | 20 | 573.58 | 1268.0 | 34869 | — |
| kem | cube | 1024 | pke-encrypt | 20 | 584.70 | 1148.0 | 34206 | — |
| kem | cube | 1024 | pke-decrypt | 20 | 356.12 | 771.00 | 56160 | — |
| kem | cube | 1024 | kem-keygen | 20 | 693.92 | 4798.0 | 28822 | — |
| kem | cube | 1024 | kem-encaps | 20 | 626.44 | 1061.0 | 31926 | — |
| kem | cube | 1024 | kem-decaps | 20 | 998.53 | 1466.0 | 20030 | — |

## 3. ML-DSA · MI=1（ΣTD）

> Cube Sign/Verify ExpandA 后 vs 旧 Host-Â（同 N=1）：ΣTD 约 **+16% / +48% / +48% / +64% / +65% / +92%**（44s/44v/65s/65v/87s/87v）。相对同表 AIV Sign/Verify：Cube 全面变慢（与 910B3 同叙事）。

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| dsa | aiv | 44 | keygen | 1 | 848.84 | 1360.0 | 1178 | 1.000 |
| dsa | aiv | 44 | sign | 1 | 3279.0 | 5967.0 | 305 | 1.000 |
| dsa | aiv | 44 | verify | 1 | 1046.8 | 1467.0 | 955 | 1.000 |
| dsa | aiv | 65 | keygen | 1 | 1428.3 | 1917.0 | 700 | 1.000 |
| dsa | aiv | 65 | sign | 1 | 2135.1 | 2613.0 | 468 | 1.000 |
| dsa | aiv | 65 | verify | 1 | 1734.2 | 2214.0 | 577 | 1.000 |
| dsa | aiv | 87 | keygen | 1 | 2456.9 | 2946.0 | 407 | 1.000 |
| dsa | aiv | 87 | sign | 1 | 3202.1 | 3684.0 | 312 | 1.000 |
| dsa | aiv | 87 | verify | 1 | 2618.6 | 3122.0 | 382 | 1.000 |
| dsa | cube | 44 | keygen | 1 | 981.64 | 1403.0 | 1019 | 1.000 |
| dsa | cube | 44 | sign | 1 | 3087.2 | 3579 | 324 | 1.000 |
| dsa | cube | 44 | verify | 1 | 1267.4 | 1650 | 789 | 1.000 |
| dsa | cube | 65 | keygen | 1 | 1579.4 | 2041.0 | 633 | 1.000 |
| dsa | cube | 65 | sign | 1 | 2383.7 | 3259 | 420 | 1.000 |
| dsa | cube | 65 | verify | 1 | 2003.6 | 2411 | 499 | 1.000 |
| dsa | cube | 87 | keygen | 1 | 2555.8 | 2981.0 | 391 | 1.000 |
| dsa | cube | 87 | sign | 1 | 3649.2 | 4458 | 274 | 1.000 |
| dsa | cube | 87 | verify | 1 | 2965.5 | 3458 | 337 | 1.000 |

## 4. ML-DSA · 多实例（ΣTD）

> AIV 行仍为历史 **N=40**（欠填；待 `FULLCHIP_AIV_N=56` 重测）。Cube **Sign/Verify** 已刷 **N=28**（950 真 AIC）；Cube KeyGen 仍为旧 N=20。

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| dsa | aiv | 44 | keygen | 40 | 849.19 | 1405.0 | 47104 | — |
| dsa | aiv | 44 | sign | 40 | 3280.4 | 3745.0 | 12194 | — |
| dsa | aiv | 44 | verify | 40 | 1039.6 | 1442.0 | 38476 | — |
| dsa | aiv | 65 | keygen | 40 | 1428.8 | 1894.0 | 27995 | — |
| dsa | aiv | 65 | sign | 40 | 2132.4 | 2577.0 | 18758 | — |
| dsa | aiv | 65 | verify | 40 | 1728.6 | 2183.0 | 23140 | — |
| dsa | aiv | 87 | keygen | 40 | 2457.5 | 2837.0 | 16277 | — |
| dsa | aiv | 87 | sign | 40 | 3197.5 | 3708.0 | 12510 | — |
| dsa | aiv | 87 | verify | 40 | 2613.7 | 3650.0 | 15304 | — |
| dsa | cube | 44 | keygen | 20 | 1043.9 | 1587.0 | 19158 | — |
| dsa | cube | 44 | sign | 28 | 3379.2 | 4024 | 8286 | — |
| dsa | cube | 44 | verify | 28 | 1375.8 | 2005 | 20351 | — |
| dsa | cube | 65 | keygen | 20 | 1645.0 | 2226.0 | 12158 | — |
| dsa | cube | 65 | sign | 28 | 2550.1 | 3631 | 10980 | — |
| dsa | cube | 65 | verify | 28 | 2105.3 | 2605 | 13300 | — |
| dsa | cube | 87 | keygen | 20 | 2626.1 | 3075.0 | 7616 | — |
| dsa | cube | 87 | sign | 28 | 3841.5 | 5478 | 7289 | — |
| dsa | cube | 87 | verify | 28 | 3099.5 | 5853 | 9034 | — |

## 5. ML-DSA aiv-ntt-shard（T_pipe @16）

> stamp `perf-lean-shard-verify-20261106T035617Z` · 真实 `POLY/A_SHARD=1` + host verify。  
> **注**：65-keygen 的 T_pipe=3420 相对同次 ΣTD≈329 偏大（Host 间隙），ΣTD 与旧值一致；其余行相对 `20261105` 波动约 ±8%。

| 算法族 | 实现路径 | 参数集 | 算子 | 分片核数 N（MULTI_INST） | 主口径 T_pipe（µs，多 Host-launch 流水墙钟） | 旁注 T_io（µs，Host 端到端） | 旁注 ΣTD（µs，msprof Task Duration 求和；无 PROF 则为 —） | 吞吐 ops/s（= N / 主口径秒） |
|---|---|---|---|---:|---:|---:|---:|---:|
| dsa-shard | aiv-shard | 44 | keygen | 16 | 677 | 709 | 240.87 | 23634 |
| dsa-shard | aiv-shard | 44 | sign | 16 | 2580.0 | 2597.0 | 2172.4 | 6202 |
| dsa-shard | aiv-shard | 44 | verify | 16 | 1157.0 | 1172.0 | 732.76 | 13829 |
| dsa-shard | aiv-shard | 65 | keygen | 16 | 3420.0 | 3451.0 | 328.81 | 4678 |
| dsa-shard | aiv-shard | 65 | sign | 16 | 2000.0 | 2013.0 | 1485.4 | 8000 |
| dsa-shard | aiv-shard | 65 | verify | 16 | 1570.0 | 1586.0 | 1127.7 | 10191 |
| dsa-shard | aiv-shard | 87 | keygen | 16 | 898 | 926 | 444.88 | 17817 |
| dsa-shard | aiv-shard | 87 | sign | 16 | 2398.0 | 2414.0 | 1965.6 | 6672 |
| dsa-shard | aiv-shard | 87 | verify | 16 | 1988.0 | 2003.0 | 1456.2 | 8048 |

## 6. SLH-DSA · MI=1 1-launch（ΣTD）

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| slh-shake | aiv | 128f | keygen | 1 | 15654.5 | 16394.0 | 64 | 1.000 |
| slh-shake | aiv | 128f | sign | 1 | 377339.9 | 378057.0 | 3 | 1.000 |
| slh-shake | aiv | 128f | verify | 1 | 24928.4 | 25446.0 | 40 | 1.000 |
| slh-shake | aiv | 192f | keygen | 1 | 27834.6 | 28575.0 | 36 | 1.000 |
| slh-shake | aiv | 192f | sign | 1 | 719664.5 | 720325.0 | 1 | 1.000 |
| slh-shake | aiv | 192f | verify | 1 | 40129.9 | 40761.0 | 25 | 1.000 |
| slh-shake | aiv | 256f | keygen | 1 | 78186.7 | 78729.0 | 13 | 1.000 |
| slh-shake | aiv | 256f | sign | 1 | 1570634.4 | 1571407.0 | 1 | 1.000 |
| slh-shake | aiv | 256f | verify | 1 | 42796.1 | 43291.0 | 23 | 1.000 |
| slh-shake | aiv | 128s | keygen | 1 | 1003519.1 | 1003278.0 | 1 | 1.000 |
| slh-shake | aiv | 128s | sign | 1 | 7733776.5 | 7735984.0 | 0 | 1.000 |
| slh-shake | aiv | 128s | verify | 1 | 8821.9 | 9389.0 | 113 | 1.000 |
| slh-shake | aiv | 192s | keygen | 1 | 1767111.0 | 1768634.0 | 1 | 1.000 |
| slh-shake | aiv | 192s | sign | 1 | 16096711.4 | 16097649.0 | 0 | 1.000 |
| slh-shake | aiv | 192s | verify | 1 | 13511.9 | 14062.0 | 74 | 1.000 |
| slh-shake | aiv | 256s | keygen | 1 | 1250497.1 | 1251243.0 | 1 | 1.000 |
| slh-shake | aiv | 256s | sign | 1 | 14864276.5 | 14865306.0 | 0 | 1.000 |
| slh-shake | aiv | 256s | verify | 1 | 21207.3 | 21747.0 | 47 | 1.000 |
| slh-sha2 | aiv | 128f | keygen | 1 | 13330.0 | 14734.0 | 75 | 1.000 |
| slh-sha2 | aiv | 128f | sign | 1 | 310973.0 | 311561.0 | 3 | 1.000 |
| slh-sha2 | aiv | 128f | verify | 1 | 19211.0 | 19841.0 | 52 | 1.000 |
| slh-sha2 | aiv | 192f | keygen | 1 | 19929.4 | 20551.0 | 50 | 1.000 |
| slh-sha2 | aiv | 192f | sign | 1 | 522734.9 | 523381.0 | 2 | 1.000 |
| slh-sha2 | aiv | 192f | verify | 1 | 28850.9 | 29429.0 | 35 | 1.000 |
| slh-sha2 | aiv | 256f | keygen | 1 | 54065.5 | 54660.0 | 18 | 1.000 |
| slh-sha2 | aiv | 256f | sign | 1 | 1098976.0 | 1100232.0 | 1 | 1.000 |
| slh-sha2 | aiv | 256f | verify | 1 | 30405.6 | 30942.0 | 33 | 1.000 |
| slh-sha2 | aiv | 128s | keygen | 1 | 850376.4 | 852099.0 | 1 | 1.000 |
| slh-sha2 | aiv | 128s | sign | 1 | 6462068.7 | 6462632.0 | 0 | 1.000 |
| slh-sha2 | aiv | 128s | verify | 1 | 6364.1 | 6919.0 | 157 | 1.000 |
| slh-sha2 | aiv | 192s | keygen | 1 | 1272247.1 | 1274598.0 | 1 | 1.000 |
| slh-sha2 | aiv | 192s | sign | 1 | 11731339.5 | 11728419.0 | 0 | 1.000 |
| slh-sha2 | aiv | 192s | verify | 1 | 10098.2 | 12316.0 | 99 | 1.000 |
| slh-sha2 | aiv | 256s | keygen | 1 | 864693.8 | 865191.0 | 1 | 1.000 |
| slh-sha2 | aiv | 256s | sign | 1 | 10588307.2 | 10597850.0 | 0 | 1.000 |
| slh-sha2 | aiv | 256s | verify | 1 | 15319.4 | 18579.0 | 65 | 1.000 |

## 7. SLH-DSA · 多实例 1-launch（ΣTD · **N=40，非 950 真满核**）

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| slh-shake | aiv | 128f | keygen | 40 | 15673.6 | 17105.0 | 2552 | — |
| slh-shake | aiv | 128f | sign | 40 | 377746.8 | 379450.0 | 106 | — |
| slh-shake | aiv | 128f | verify | 40 | 27266.9 | 28239.0 | 1467 | — |
| slh-shake | aiv | 192f | keygen | 40 | 27855.3 | 29309.0 | 1436 | — |
| slh-shake | aiv | 192f | sign | 40 | 720252.7 | 727858.0 | 56 | — |
| slh-shake | aiv | 192f | verify | 40 | 40997.3 | 42060.0 | 976 | — |
| slh-shake | aiv | 256f | keygen | 40 | 78267.3 | 79835.0 | 511 | — |
| slh-shake | aiv | 256f | sign | 40 | 1572740.2 | 1574485.0 | 25 | — |
| slh-shake | aiv | 256f | verify | 40 | 45019.5 | 46040.0 | 889 | — |
| slh-shake | aiv | 128s | keygen | 40 | 1004426.1 | 1005474.0 | 40 | — |
| slh-shake | aiv | 128s | sign | 40 | 7741666.7 | 7743962.0 | 5 | — |
| slh-shake | aiv | 128s | verify | 40 | 9601.9 | 10674.0 | 4166 | — |
| slh-shake | aiv | 192s | keygen | 40 | 1768550.6 | 1770768.0 | 23 | — |
| slh-shake | aiv | 192s | sign | 40 | 16109113.6 | 16113994.0 | 2 | — |
| slh-shake | aiv | 192s | verify | 40 | 14664.1 | 15728.0 | 2728 | — |
| slh-shake | aiv | 256s | keygen | 40 | 1251605.7 | 1253235.0 | 32 | — |
| slh-shake | aiv | 256s | sign | 40 | 14875820.2 | 14879256.0 | 3 | — |
| slh-shake | aiv | 256s | verify | 40 | 22211.4 | 23217.0 | 1801 | — |
| slh-sha2 | aiv | 128f | keygen | 40 | 13340.6 | 14852.0 | 2998 | — |
| slh-sha2 | aiv | 128f | sign | 40 | 311157.4 | 319415.0 | 129 | — |
| slh-sha2 | aiv | 128f | verify | 40 | 19949.0 | 20956.0 | 2005 | — |
| slh-sha2 | aiv | 192f | keygen | 40 | 19943.9 | 21478.0 | 2006 | — |
| slh-sha2 | aiv | 192f | sign | 40 | 523325.4 | 525248.0 | 76 | — |
| slh-sha2 | aiv | 192f | verify | 40 | 29860.4 | 30865.0 | 1340 | — |
| slh-sha2 | aiv | 256f | keygen | 40 | 54116.6 | 55658.0 | 739 | — |
| slh-sha2 | aiv | 256f | sign | 40 | 1100472.5 | 1102646.0 | 36 | — |
| slh-sha2 | aiv | 256f | verify | 40 | 32045.2 | 33151.0 | 1248 | — |
| slh-sha2 | aiv | 128s | keygen | 40 | 851172.1 | 853902.0 | 47 | — |
| slh-sha2 | aiv | 128s | sign | 40 | 6468361.8 | 6470332.0 | 6 | — |
| slh-sha2 | aiv | 128s | verify | 40 | 7183.5 | 8309.0 | 5568 | — |
| slh-sha2 | aiv | 192s | keygen | 40 | 1273200.9 | 1276452.0 | 31 | — |
| slh-sha2 | aiv | 192s | sign | 40 | 11742790.1 | 11741231.0 | 3 | — |
| slh-sha2 | aiv | 192s | verify | 40 | 10624.4 | 11658.0 | 3765 | — |
| slh-sha2 | aiv | 256s | keygen | 40 | 865347.9 | 866983.0 | 46 | — |
| slh-sha2 | aiv | 256s | sign | 40 | 10606667.9 | 10604106.0 | 4 | — |
| slh-sha2 | aiv | 256s | verify | 40 | 16259.5 | 17198.0 | 2460 | — |

## 8. SLH-DSA SHARD+图（T_pipe @35）

> stamp `perf-lean-slh-shard-verify-20261106T040105Z` · `REQUIRE_VERIFY`/run.sh verify 绿。长 sign 若干次 msprof 无 `PROF_*`（ΣTD=—），主栏仍用 **T_pipe**。

| 算法族 | 实现路径 | 参数集 | 算子 | 分片核数 N（MULTI_INST） | 主口径 T_pipe（µs，多 Host-launch 流水墙钟） | 旁注 T_io（µs，Host 端到端） | 旁注 ΣTD（µs，msprof Task Duration 求和；无 PROF 则为 —） | 吞吐 ops/s（= N / 主口径秒） |
|---|---|---|---|---:|---:|---:|---:|---:|
| slh-shake-shard | aiv | 128f | keygen | 35 | 1796.0 | 1821.0 | — | 19488 |
| slh-shake-shard | aiv | 128f | sign | 35 | 112304.0 | 112335.0 | — | 312 |
| slh-shake-shard | aiv | 128f | verify | 35 | 27686.0 | 28040.0 | 27264.9 | 1264 |
| slh-shake-shard | aiv | 192f | keygen | 35 | 2604.0 | 2622.0 | — | 13441 |
| slh-shake-shard | aiv | 192f | sign | 35 | 215237.0 | 215270.0 | — | 163 |
| slh-shake-shard | aiv | 192f | verify | 35 | 41476.0 | 41858.0 | 40997.1 | 844 |
| slh-shake-shard | aiv | 256f | keygen | 35 | 4909.0 | 4933.0 | — | 7130 |
| slh-shake-shard | aiv | 256f | sign | 35 | 392192.0 | 392228.0 | — | 89 |
| slh-shake-shard | aiv | 256f | verify | 35 | 46963.0 | 47353.0 | 45020.1 | 745 |
| slh-shake-shard | aiv | 128s | keygen | 35 | 48248.0 | 48270.0 | — | 725 |
| slh-shake-shard | aiv | 128s | sign | 35 | 1047453.0 | 1047496.0 | — | 33 |
| slh-shake-shard | aiv | 128s | verify | 35 | 9853.0 | 10228.0 | 9362.6 | 3552 |
| slh-shake-shard | aiv | 192s | keygen | 35 | 102192.0 | 102219.0 | — | 342 |
| slh-shake-shard | aiv | 192s | sign | 35 | 4300504.0 | 4300562.0 | — | 8 |
| slh-shake-shard | aiv | 192s | verify | 35 | 15300.0 | 15639.0 | 14667.6 | 2288 |
| slh-shake-shard | aiv | 256s | keygen | 35 | 63054.0 | 63074.0 | — | 555 |
| slh-shake-shard | aiv | 256s | sign | 35 | 5413512.0 | 5413572.0 | — | 6 |
| slh-shake-shard | aiv | 256s | verify | 35 | 22666.0 | 23041.0 | 22216.4 | 1544 |
| slh-sha2-shard | aiv | 128f | keygen | 35 | 2061.0 | 2089.0 | — | 16982 |
| slh-sha2-shard | aiv | 128f | sign | 35 | 68833.0 | 68864.0 | — | 508 |
| slh-sha2-shard | aiv | 128f | verify | 35 | 20491.0 | 20885.0 | 19951.1 | 1708 |
| slh-sha2-shard | aiv | 192f | keygen | 35 | 2381.0 | 2407.0 | — | 14700 |
| slh-sha2-shard | aiv | 192f | sign | 35 | 165772.0 | 165804.0 | — | 211 |
| slh-sha2-shard | aiv | 192f | verify | 35 | 30037.0 | 30351.0 | 29553.0 | 1165 |
| slh-sha2-shard | aiv | 256f | keygen | 35 | 4442.0 | 4467.0 | — | 7879 |
| slh-sha2-shard | aiv | 256f | sign | 35 | 296692.0 | 296728.0 | — | 118 |
| slh-sha2-shard | aiv | 256f | verify | 35 | 32565.0 | 32932.0 | 32046.3 | 1075 |
| slh-sha2-shard | aiv | 128s | keygen | 35 | 43865.0 | 43891.0 | — | 798 |
| slh-sha2-shard | aiv | 128s | sign | 35 | 811547.0 | 811594.0 | — | 43 |
| slh-sha2-shard | aiv | 128s | verify | 35 | 7744.0 | 8071.0 | 7179.1 | 4520 |
| slh-sha2-shard | aiv | 192s | keygen | 35 | 84089.0 | 84115.0 | — | 416 |
| slh-sha2-shard | aiv | 192s | sign | 35 | 3408021.0 | 3408172.0 | — | 10 |
| slh-sha2-shard | aiv | 192s | verify | 35 | 11181.0 | 11548.0 | 10629.1 | 3130 |
| slh-sha2-shard | aiv | 256s | keygen | 35 | 54871.0 | 54898.0 | — | 638 |
| slh-sha2-shard | aiv | 256s | sign | 35 | 4144547.0 | 4144592.0 | — | 8 |
| slh-sha2-shard | aiv | 256s | verify | 35 | 16736.0 | 17115.0 | 16263.9 | 2091 |

## 950 跨 launch GM 可见性

| 代码路径 | 症状 | 修复与验收状态 |
|---|---|---|
| DSA sign a-shard | Body 拒签死循环挂起 | 已修 `3adcc3de`；§5 已重测 |
| DSA verify a-shard | 跑完但 false-reject（ok mismatch） | 已修 `cd5904c7`；§5 已重测 |
| DSA keygen POLY shard | 跑完但 pk/sk mismatch | 已修 `cd5904c7`；§5 已重测 |
| KEM/DSA/SLH 1-launch | 无跨 launch 落盘 | 低风险（另有 Host D2H 标量写类，cube/SLH 已修） |
| SLH SHARD+图 | Host 改 phase + 既有 DataCopy | §8 门禁重测 36/36 |

门禁闭环见 [`GATE_950.md`](probe-stable-ops-950/GATE_950.md)；failfast 真分片 9/9：`failfast-shard9-gate-20261106T033900Z`。

