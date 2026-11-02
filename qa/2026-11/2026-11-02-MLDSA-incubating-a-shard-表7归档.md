# 2026-11-02 · ML-DSA incubating a-shard · by-route 表7 归档

关键字：**表7** · **incubating** · **aiv-ntt shard** · **旧 incubating 表7已归档** · by-route 现行 **§7** = stable

## 为何归档

`examples/stable/ml-dsa/*/aiv-ntt-shard/` 已晋级并写入 by-route（910B3 · 18/18）。  
用户决策：incubating 对照数迁入本 daylog，**勿写回** by-route。  
**代码树不删**：`examples/incubating/ml-dsa/.../*-row-shard` / `*-a-shard` 仍保留；仅去掉 by-route 展示栏。  
同日再命名：by-route 交付栏不再叫「7s」，直接叫 **§7 / 表7**（stable `aiv-ntt-shard`）。

交付读数：[`../pqc_operators_perf_by_route.md`](../pqc_operators_perf_by_route.md) **§7**（stable）。  
stable 目录决策：[2026-11-02-MLDSA-stable多核单用例目录决策.md](2026-11-02-MLDSA-stable多核单用例目录决策.md)。  
incubating 取证：[2026-11-02-CANNLab-910B3重测-F203204作废清单.md](2026-11-02-CANNLab-910B3重测-F203204作废清单.md)。

## 原 by-route incubating 表7（对照；已迁出）

> 主栏 = **`T_pipe`**（多-launch）；推荐档 **N=16**。  
> **本归档表 7（incubating）**：CANNLab **910B3** · 2026-11-02 · 18/18 PASS（incubating 路径）。  
> 与 by-route 现行 **表7（stable）** 同号不同树——读交付请去 by-route §7。

### 代码用例（仍可跑；不入 by-route）

| 算子 | 路径 | 推荐 flag |
|------|------|-----------|
| KeyGen | `examples/incubating/ml-dsa/ml-dsa-{44,65,87}/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-{ps}-row-shard` | `DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 MULTI_INST=16` |
| Sign | `…/exp-fips204-mldsa-sign-aiv-ntt-{ps}-a-shard` | `DSA_SIGN_A_SHARD=1 MULTI_INST=16` |
| Verify | `…/exp-fips204-mldsa-verify-aiv-ntt-{ps}-a-shard` | `DSA_VERIFY_A_SHARD=1 MULTI_INST=16` |

跑法对照：`SHARD_TREE=incubating bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard`。

### 归档表 7 · NPU `T_pipe` @ N=16（910B3 · incubating · 2026-11-02）

| 参数 | 算子 | launches | `T_pipe`（µs） | T_io（µs） | lean ΣTD（µs） |
|-----:|------|---------:|---------------:|-----------:|---------------:|
| 44 | KeyGen | 5 | **892** | 941 | 261.1 |
| 65 | KeyGen | 5 | **975** | 1028 | 351.1 |
| 87 | KeyGen | 5 | **1114** | 1164 | 449.8 |
| 44 | Sign | 3 | **2876** | 2905 | 2286.4 |
| 65 | Sign | 3 | **2155** | 2184 | 1574.9 |
| 87 | Sign | 3 | **2685** | 2715 | 2106.2 |
| 44 | Verify | 3 | **1338** | 1368 | 724.8 |
| 65 | Verify | 3 | **1704** | 1735 | 1106.4 |
| 87 | Verify | 3 | **2092** | 2120 | 1458.3 |

### 相对 base N=1（同树 flags=0）

| 算子 | η_Tio（44/65/87） | η_ΣTD（设备） |
|------|------------------:|--------------:|
| KeyGen | 0.97 / 1.86 / 2.35× | 2.93 / 3.81 / 4.77× |
| Sign | 1.28 / 1.21 / 1.33× | 1.39 / 1.32 / 1.45× |
| Verify | 1.10 / 1.23 / 1.38× | 1.35 / 1.45 / 1.63× |

N=4/8 扫点：KeyGen 仍 **N=16 最优**；Sign/Verify 8≈16。

## 与 by-route §7（stable）的关系

两树数字接近属预期（同源晋级）。**勿**把本归档 incubating 数与 by-route **§7 / 表7** 混写成「当前交付主栏」。  
现行交付主栏仅 by-route **§7**（stable `aiv-ntt-shard`）；本文件保留旧 incubating 数字供对照。
