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
| AIV（Vector） | 满核档 **N=56** | **56**（28×2） | §2/§4/§7/`mc950` 已吃满 |
| Cube（AIC 组） | 满核档 **N=28** | **28** | §2/§4 已吃满；仅 **Sign/Verify** 另按设备 ExpandA 重刷（KeyGen 无 ExpandA 债） |
| DSA aiv-ntt-shard | **N=16** | 设计分片宽（非吃满卡） | 与 910 交付栏一致；**不在** `mc950` 内 |
| SLH SHARD+图 | **N=56** | ≤56 | §8 已吃满可用 AIV |

> §2/§4/§7/§8 主体：`mc950` stamp `perf-lean-mc950-20261106T110717Z`（**108/108 PASS**）。  
> **Cube Sign/Verify（§3/§4）**：设备 ExpandA 重测覆盖（stamp `20261111T111507Z` · `dsa-cube-sv`；reject×3 PASS）——**覆盖** mc950 同期 Host-Â Cube SV 行。  
> **选型（2026-11-12）**：ML-DSA 单用例 **主看 AIV**（MI=1 → shard 辅助 → Cube 对照）→ [`qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](../qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)。

**vs 910B3（ΣTD，同口径；MI=1 对照仍有效）**

| 子集 | 中位 ratio | 读数 |
|---|---:|---|
| ML-KEM/PKE · MI=1（36 行） | **0.99** | 多数持平；Cube Decrypt 约 **0.78–0.82**（950 更快） |
| ML-DSA · MI=1（18 行） | **~1.1+** | AIV/KeyGen 约慢 5–15%；**Cube SV 含 ExpandA 后相对 910 亦升高**（见 §3） |
| SLH-DSA · MI=1（对拍 910 AIV 行） | **~1.04** | SHAKE 约慢 **8–14%**；SHA2 近 1.0 |
| 真满核 @56/28 | — | 勿再与 910 @40/20 直接比吞吐；§2/§4/§7 已是 950 整卡档 |

单实例时延大体同级；满核吞吐以本表 §2/§4/§7/§8 为准。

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
| 加速比 η | `ΣTD(N=1) / ΣTD(N)`；满核档相对同算子 §1/§3/§6 MI=1 |


**行排序（对齐 910B3 / by-route）**

- **ML-KEM**：实现路径 aiv→cube · 参数集 512→768→1024 · 算子 pke-*（仅 §1 MI=1）/ kem-keygen→kem-encaps→kem-decaps（§2 真满核无 PKE）
- **ML-DSA / DSA-shard**：实现路径 aiv→cube（shard 仅 aiv）· 参数集 44→65→87 · 算子 keygen→sign→verify
- **SLH-DSA**：哈希 shake→sha2 · 参数集 128f→192f→256f→128s→192s→256s · 算子 keygen→sign→verify

**测量 stamp**

| 表中章节范围 | 测量 stamp | 覆盖用例数 |
|---|---|---:|
| §1、§3、§6（MI=1） | `perf-lean-20261105T205059Z` | 90 行 |
| §2、§4、§7、§8（真满核 + SLH shard@56） | `perf-lean-mc950-20261106T110717Z` | **108/108 PASS**（`mc950`） |
| §5 DSA aiv-ntt-shard | `perf-lean-shard-verify-20261106T035617Z` | **9/9**（`REQUIRE_VERIFY=1`） |

**覆盖**：`mc950` 真满核重测 **108/108**；MI=1 / DSA shard 沿用既有 stamp。DSA 跨 launch GM：`3adcc3de` / `cd5904c7`。

**原始 TSV**：[`perf-lean-mc950-20261106T110717Z.tsv`](probe-stable-ops-950/results/perf-lean-mc950-20261106T110717Z.tsv) · [`perf-lean-20261105T205059Z.tsv`](probe-stable-ops-950/results/perf-lean-20261105T205059Z.tsv) · [`perf-lean-shard-verify-20261106T035617Z.tsv`](probe-stable-ops-950/results/perf-lean-shard-verify-20261106T035617Z.tsv)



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

## 2. ML-KEM · 真满核 MULTI_INST（ΣTD · **AIV N=56 / Cube N=28**）

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| kem | aiv | 512 | kem-keygen | 56 | 293.10 | 772.00 | 191064 | 0.980 |
| kem | aiv | 512 | kem-encaps | 56 | 537.68 | 930.00 | 104151 | 0.993 |
| kem | aiv | 512 | kem-decaps | 56 | 726.86 | 1146.0 | 77043 | 0.994 |
| kem | aiv | 768 | kem-keygen | 56 | 512.53 | 999.00 | 109261 | 0.987 |
| kem | aiv | 768 | kem-encaps | 56 | 839.58 | 1328.0 | 66700 | 0.995 |
| kem | aiv | 768 | kem-decaps | 56 | 1081.2 | 1426.0 | 51793 | 0.995 |
| kem | aiv | 1024 | kem-keygen | 56 | 813.38 | 1269.0 | 68849 | 0.992 |
| kem | aiv | 1024 | kem-encaps | 56 | 1216.2 | 1644.0 | 46044 | 0.996 |
| kem | aiv | 1024 | kem-decaps | 56 | 1545.7 | 1925.0 | 36229 | 0.998 |
| kem | cube | 512 | kem-keygen | 28 | 264.06 | 841.00 | 106037 | 0.978 |
| kem | cube | 512 | kem-encaps | 28 | 275.73 | 742.00 | 101547 | 0.988 |
| kem | cube | 512 | kem-decaps | 28 | 496.71 | 1976.0 | 56371 | 0.985 |
| kem | cube | 768 | kem-keygen | 28 | 441.65 | 846.00 | 63399 | 0.986 |
| kem | cube | 768 | kem-encaps | 28 | 423.58 | 849.00 | 66103 | 0.992 |
| kem | cube | 768 | kem-decaps | 28 | 720.11 | 1289.0 | 38883 | 0.991 |
| kem | cube | 1024 | kem-keygen | 28 | 695.99 | 1145.0 | 40230 | 0.993 |
| kem | cube | 1024 | kem-encaps | 28 | 627.54 | 1038.0 | 44619 | 0.998 |
| kem | cube | 1024 | kem-decaps | 28 | 1000.6 | 1432.0 | 27983 | 0.995 |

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

## 4. ML-DSA · 真满核 MULTI_INST（ΣTD · **AIV N=56 / Cube N=28**）

> AIV 与 Cube **KeyGen**：`mc950` 真满核（**KeyGen 不走 ExpandA/Host-Â**，本行有效，无需因 SV 重测作废）。  
> Cube **Sign/Verify**：设备 ExpandA stamp `20261111T111507Z`（覆盖 mc950 同期 Host-Â SV 同格）。

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| dsa | aiv | 44 | keygen | 56 | 850.93 | 1256.0 | 65810 | 0.998 |
| dsa | aiv | 44 | sign | 56 | 3282.0 | 3672.0 | 17063 | 0.999 |
| dsa | aiv | 44 | verify | 56 | 1045.8 | 1439.0 | 53549 | 1.001 |
| dsa | aiv | 65 | keygen | 56 | 1431.9 | 1840.0 | 39110 | 0.997 |
| dsa | aiv | 65 | sign | 56 | 2134.8 | 2565.0 | 26232 | 1.000 |
| dsa | aiv | 65 | verify | 56 | 1731.2 | 2302.0 | 32348 | 1.002 |
| dsa | aiv | 87 | keygen | 56 | 2458.6 | 2887.0 | 22777 | 0.999 |
| dsa | aiv | 87 | sign | 56 | 3201.1 | 3639.0 | 17494 | 1.000 |
| dsa | aiv | 87 | verify | 56 | 2614.0 | 3058.0 | 21423 | 1.002 |
| dsa | cube | 44 | keygen | 28 | 1062.3 | 2364.0 | 26359 | 0.924 |
| dsa | cube | 44 | sign | 28 | 3379.2 | 4024 | 8286 | — |
| dsa | cube | 44 | verify | 28 | 1375.8 | 2005 | 20351 | — |
| dsa | cube | 65 | keygen | 28 | 1662.7 | 2182.0 | 16840 | 0.950 |
| dsa | cube | 65 | sign | 28 | 2550.1 | 3631 | 10980 | — |
| dsa | cube | 65 | verify | 28 | 2105.3 | 2605 | 13300 | — |
| dsa | cube | 87 | keygen | 28 | 2634.1 | 3837.0 | 10630 | 0.970 |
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

## 7. SLH-DSA · 真满核 1-launch（ΣTD · **N=56**）

| 算法族 | 实现路径 | 参数集 | 算子 | 并行实例数 N（MULTI_INST） | 主口径 ΣTD（µs，msprof Task Duration 求和） | 旁注 T_io（µs，Host 端到端） | 吞吐 ops/s（= N / 主口径秒） | 相对 N=1 的加速比 η |
|---|---|---|---|---:|---:|---:|---:|---:|
| slh-shake | aiv | 128f | keygen | 56 | 15665.1 | 17285 | 3575 | 0.999 |
| slh-shake | aiv | 128f | sign | 56 | 377601.5 | 380255.0 | 148 | 0.999 |
| slh-shake | aiv | 128f | verify | 56 | 27272.8 | 28368 | 2053 | 0.914 |
| slh-shake | aiv | 192f | keygen | 56 | 27852.1 | 29463 | 2011 | 0.999 |
| slh-shake | aiv | 192f | sign | 56 | 720302.9 | 722271.0 | 78 | 0.999 |
| slh-shake | aiv | 192f | verify | 56 | 40958.5 | 48355 | 1367 | 0.980 |
| slh-shake | aiv | 256f | keygen | 56 | 78245.1 | 79943 | 716 | 0.999 |
| slh-shake | aiv | 256f | sign | 56 | 1572024.4 | 1574360.0 | 36 | 0.999 |
| slh-shake | aiv | 256f | verify | 56 | 45024.7 | 46099 | 1244 | 0.951 |
| slh-shake | aiv | 128s | keygen | 56 | 1003982.3 | 1012605.0 | 56 | 1.000 |
| slh-shake | aiv | 128s | sign | 56 | 7742763.9 | 7744768.0 | 7 | 0.999 |
| slh-shake | aiv | 128s | verify | 56 | 9601.8 | 10639 | 5832 | 0.919 |
| slh-shake | aiv | 192s | keygen | 56 | 1768722.6 | 1770282.0 | 32 | 0.999 |
| slh-shake | aiv | 192s | sign | 56 | 16107270.9 | 16111302.0 | 3 | 0.999 |
| slh-shake | aiv | 192s | verify | 56 | 14662.6 | 15852 | 3819 | 0.922 |
| slh-shake | aiv | 256s | keygen | 56 | 1251543.8 | 1254954.0 | 45 | 0.999 |
| slh-shake | aiv | 256s | sign | 56 | 14877575.9 | 14879493.0 | 4 | 0.999 |
| slh-shake | aiv | 256s | verify | 56 | 22218.3 | 23226 | 2520 | 0.954 |
| slh-sha2 | aiv | 128f | keygen | 56 | 13337.4 | 14943 | 4199 | 0.999 |
| slh-sha2 | aiv | 128f | sign | 56 | 311147.3 | 313000.0 | 180 | 0.999 |
| slh-sha2 | aiv | 128f | verify | 56 | 19947.7 | 21009 | 2807 | 0.963 |
| slh-sha2 | aiv | 192f | keygen | 56 | 19935.5 | 21619 | 2809 | 1.000 |
| slh-sha2 | aiv | 192f | sign | 56 | 522946.9 | 524758.0 | 107 | 1.000 |
| slh-sha2 | aiv | 192f | verify | 56 | 29868.0 | 30950 | 1875 | 0.966 |
| slh-sha2 | aiv | 256f | keygen | 56 | 54094.2 | 55758 | 1035 | 0.999 |
| slh-sha2 | aiv | 256f | sign | 56 | 1100062.3 | 1102320.0 | 51 | 0.999 |
| slh-sha2 | aiv | 256f | verify | 56 | 32032.2 | 33151 | 1748 | 0.949 |
| slh-sha2 | aiv | 128s | keygen | 56 | 850942.8 | 853776.0 | 66 | 0.999 |
| slh-sha2 | aiv | 128s | sign | 56 | 6466958.6 | 6470059.0 | 9 | 0.999 |
| slh-sha2 | aiv | 128s | verify | 56 | 7187.8 | 8272.0 | 7791 | 0.885 |
| slh-sha2 | aiv | 192s | keygen | 56 | 1273052.2 | 1276503.0 | 44 | 0.999 |
| slh-sha2 | aiv | 192s | sign | 56 | 11740433.0 | 11743067.0 | 5 | 0.999 |
| slh-sha2 | aiv | 192s | verify | 56 | 10715.0 | 11764 | 5226 | 0.942 |
| slh-sha2 | aiv | 256s | keygen | 56 | 865203.7 | 866883.0 | 65 | 0.999 |
| slh-sha2 | aiv | 256s | sign | 56 | 10606067.1 | 10605475.0 | 5 | 0.998 |
| slh-sha2 | aiv | 256s | verify | 56 | 16273.0 | 17322 | 3441 | 0.941 |

## 8. SLH-DSA SHARD+图（T_pipe · **N=56**）

| 算法族 | 实现路径 | 参数集 | 算子 | 分片核数 N | 主口径 T_pipe（µs） | 旁注 T_io（µs） | 旁注 ΣTD（µs） | 吞吐 ops/s（= N / T_pipe 秒） |
|---|---|---|---|---:|---:|---:|---:|---:|
| slh-shake-shard | aiv | 128f | keygen | 56 | 1850.0 | 1876.0 | — | 30270 |
| slh-shake-shard | aiv | 128f | sign | 56 | 93110 | 93140 | — | 601 |
| slh-shake-shard | aiv | 128f | verify | 56 | 27713 | 28308 | 27281.0 | 2021 |
| slh-shake-shard | aiv | 192f | keygen | 56 | 2129.0 | 2147.0 | — | 26303 |
| slh-shake-shard | aiv | 192f | sign | 56 | 204832.0 | 204857.0 | — | 273 |
| slh-shake-shard | aiv | 192f | verify | 56 | 41423 | 41998 | 40958.9 | 1352 |
| slh-shake-shard | aiv | 256f | keygen | 56 | 4894.0 | 4917.0 | — | 11443 |
| slh-shake-shard | aiv | 256f | sign | 56 | 386938.0 | 386977.0 | — | 145 |
| slh-shake-shard | aiv | 256f | verify | 56 | 45452 | 46059 | 45029.4 | 1232 |
| slh-shake-shard | aiv | 128s | keygen | 56 | 48160 | 48188 | — | 1163 |
| slh-shake-shard | aiv | 128s | sign | 56 | 1059116.0 | 1059161.0 | — | 53 |
| slh-shake-shard | aiv | 128s | verify | 56 | 10035 | 10527 | 9600.6 | 5580 |
| slh-shake-shard | aiv | 192s | keygen | 56 | 67109 | 67137 | — | 834 |
| slh-shake-shard | aiv | 192s | sign | 56 | 4041794.0 | 4041848.0 | — | 14 |
| slh-shake-shard | aiv | 192s | verify | 56 | 15086 | 15701 | 14664.1 | 3712 |
| slh-shake-shard | aiv | 256s | keygen | 56 | 62981 | 63009 | — | 889 |
| slh-shake-shard | aiv | 256s | sign | 56 | 5397201.0 | 5397307.0 | — | 10 |
| slh-shake-shard | aiv | 256s | verify | 56 | 22654 | 23151 | 22216.0 | 2472 |
| slh-sha2-shard | aiv | 128f | keygen | 56 | 1746.0 | 1773.0 | — | 32073 |
| slh-sha2-shard | aiv | 128f | sign | 56 | 68741 | 68765 | — | 815 |
| slh-sha2-shard | aiv | 128f | verify | 56 | 20444 | 21045 | 19947.3 | 2739 |
| slh-sha2-shard | aiv | 192f | keygen | 56 | 1984.0 | 2011.0 | — | 28226 |
| slh-sha2-shard | aiv | 192f | sign | 56 | 158309.0 | 158342.0 | — | 354 |
| slh-sha2-shard | aiv | 192f | verify | 56 | 30375 | 30958 | 29867.8 | 1844 |
| slh-sha2-shard | aiv | 256f | keygen | 56 | 4673.0 | 4700.0 | — | 11984 |
| slh-sha2-shard | aiv | 256f | sign | 56 | 295744.0 | 295778.0 | — | 189 |
| slh-sha2-shard | aiv | 256f | verify | 56 | 32504 | 33118 | 32040.9 | 1723 |
| slh-sha2-shard | aiv | 128s | keygen | 56 | 43661 | 43688 | — | 1283 |
| slh-sha2-shard | aiv | 128s | sign | 56 | 811811.0 | 811858.0 | — | 69 |
| slh-sha2-shard | aiv | 128s | verify | 56 | 7674.0 | 8357.0 | 7187.8 | 7297 |
| slh-sha2-shard | aiv | 192s | keygen | 56 | 59787 | 59808 | — | 937 |
| slh-sha2-shard | aiv | 192s | sign | 56 | 3238602.0 | 3238653.0 | — | 17 |
| slh-sha2-shard | aiv | 192s | verify | 56 | 11255 | 11847 | 10714.7 | 4976 |
| slh-sha2-shard | aiv | 256s | keygen | 56 | 54863 | 54891 | — | 1021 |
| slh-sha2-shard | aiv | 256s | sign | 56 | 4147689.0 | 4147751.0 | — | 14 |
| slh-sha2-shard | aiv | 256s | verify | 56 | 16899 | 17509 | 16272.4 | 3314 |

## 950 跨 launch GM 可见性

| 代码路径 | 症状 | 修复与验收状态 |
|---|---|---|
| DSA sign a-shard | Body 拒签死循环挂起 | 已修 `3adcc3de`；§5 已重测 |
| DSA verify a-shard | 跑完但 false-reject（ok mismatch） | 已修 `cd5904c7`；§5 已重测 |
| DSA keygen POLY shard | 跑完但 pk/sk mismatch | 已修 `cd5904c7`；§5 已重测 |
| KEM/DSA/SLH 1-launch | 无跨 launch 落盘 | 低风险（另有 Host D2H 标量写类，cube/SLH 已修） |
| SLH SHARD+图 | Host 改 phase + 既有 DataCopy | §8 `mc950` @N=56 · 36/36 |

门禁闭环见 [`GATE_950.md`](probe-stable-ops-950/GATE_950.md)；failfast 真分片 9/9：`failfast-shard9-gate-20261106T033900Z`。

