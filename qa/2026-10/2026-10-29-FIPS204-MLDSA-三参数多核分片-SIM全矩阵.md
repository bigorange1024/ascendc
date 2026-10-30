# 2026-10-29 · FIPS204 ML-DSA 三参数组 × 三算子多核分片 · SIM 全矩阵

关键字：**ROW/POLY/PREP_SHARD** · **DSA_SIGN_A_SHARD** · **DSA_VERIFY_A_SHARD** · F205 V2 Host multi-launch · SIM tick · **4.24×** · **多核单用例可行** · NPU 待上机

> 补记（2026-10-30）：扩写实验步骤/结果/可行性结论；9 棵分片树补 `[T_io]`；上机脚本就绪，**可安排 NPU 实测**。

## 1. 目标与语义（多核单用例）

| 概念 | 含义 | 本轮是否做 |
|------|------|------------|
| **多核单用例** | **1 份** KeyGen/Sign/Verify；`MULTI_INST=N` = **N 个 AIV 分片** ExpandA / PREP-S | **本轮主线** |
| 满核每核一例 | `blockDim=N`，每 AIV 各跑完整算子（吞吐） | 否（另有 `mldsa_aiv_fullchip_*`） |
| Host 形态 | **禁 SyncAll**；段间 `aclrtSynchronizeStream`（Prep → Â-SHARD → Body/REDUCE） | 是（F205 V2） |

结论先行：**多核单用例在正确性与 SIM 性能上均可行**；KeyGen 收益最大，Sign/Verify 为中等（~1.3–1.5×），值得上机用 T_io / lean ΣTD 复核。

## 2. 实验树（9 棵 incubating）

| 参数 | KeyGen | Sign | Verify |
|------|--------|------|--------|
| 44 | [`…-44-row-shard`](../../examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard/) | [`…-44-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-44-a-shard/) | [`…-44-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-44-a-shard/) |
| 65 | [`…-65-row-shard`](../../examples/incubating/ml-dsa/ml-dsa-65/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-65-row-shard/) | [`…-65-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-65/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-65-a-shard/) | [`…-65-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-65/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-65-a-shard/) |
| 87 | [`…-87-row-shard`](../../examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-87-row-shard/) | [`…-87-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-87-a-shard/) | [`…-87-a-shard`](../../examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-87-a-shard/) |

### 开关与相位

| 算子 | 环境变量 | Host 相位（分片开） | `MULTI_INST` 语义 |
|------|----------|---------------------|-------------------|
| KeyGen | `DSA_KEYGEN_ROW_SHARD` / `POLY_SHARD` / `PREP_SHARD` | Prep(±PrepS) → Â-poly/行 SHARD → REDUCE | 分片核数；**slots=1** |
| Sign | `DSA_SIGN_A_SHARD=1` | Prep → Â-SHARD → SignBody | 同上 |
| Verify | `DSA_VERIFY_A_SHARD=1` | Prep → Â-SHARD → VerifyBody | 同上 |

参数表（K,L,η）：44=(4,4,2)；65=(6,5,4)；87=(8,7,2)。65/87 KeyGen ws 扩到 **256KiB**（避 circular/overlap）；seed 放 Â 之后。

## 3. 实验步骤（本窗口实际执行）

### 3.1 脚手架与正确性

1. 从 44 KeyGen row-shard / Sign·Verify a-shard 拉出 65/87 同构树；对齐 packing / NTT / workspace。
2. **CPU ACVP**：每树 `bash run.sh -r cpu`  
   - 基线（flags=0，`MULTI_INST=1`）  
   - 分片最优档（见下）  
   → **9/9 树 × base+shard 全绿**。
3. Sign/Verify 亦跑 `A_SHARD=1 MULTI_INST=16` ACVP **PASS**。

### 3.2 SIM 矩阵（Total tick，初步优化依据）

统一：`bash run.sh -r sim -v Ascend910B4`；读 SIM Total tick；禁 host wall。

**KeyGen（详表见 [`2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md`](2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md)）**

1. 44：扫 ROW / POLY / PREP × N∈{1,4,8,16} → 最优 **POLY+PREP @ N=16**。  
2. 65/87：同最优档对基线（`ROW=0 POLY=0 N=1`）出倍率。

**Sign**

1. 44：`base` vs `A_SHARD` @ N=1/4/16。  
2. 65/87：`base` vs `A_SHARD` @ N=16（最优档）。

**Verify**

1. 44/65/87：`base` vs `A_SHARD` @ N=16。

### 3.3 最优档命令（可复现）

```bash
# KeyGen · POLY+PREP · N=16（44/65/87 各自行目录）
DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 MULTI_INST=16 \
  bash run.sh -r sim -v Ascend910B4

# Sign · Â-shard · N=16
DSA_SIGN_A_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4

# Verify · Â-shard · N=16
DSA_VERIFY_A_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```

## 4. 实验结果（SIM）

### 4.1 KeyGen · POLY+PREP N=16

| 参数 | 基线 N=1 | POLY+PREP N=16 | 倍率 |
|------|--------:|---------------:|-----:|
| 44 | **1564851** | **609224** | **2.57×** |
| 65 | **2755167** | **795351** | **3.46×** |
| 87 | **4586317** | **1082321** | **4.24×** |

TSV：[`artifacts/mldsa-kg-sim-all.tsv`](artifacts/mldsa-kg-sim-all.tsv)（副本亦在 `/opt/cursor/artifacts/`）  
44 全扫描另见 [`artifacts/mldsa44-keygen-sim-matrix.tsv`](artifacts/mldsa44-keygen-sim-matrix.tsv)（行分片@4 ≈1.68×；叠 PREP→2.21×；纯 poly 需 N≥8 才追上行）。

### 4.2 Sign · A_SHARD

| 参数 | 基线 | ashard N=1 | ashard N=4 | ashard N=16 | 最优倍率 |
|------|-----:|-----------:|-----------:|------------:|--------:|
| 44 | **6583072** | 5766721 | 5129181 | **4956682** | **1.33×** |
| 65 | **4451242** | — | — | **3468154** | **1.28×** |
| 87 | **6559202** | — | — | **4592227** | **1.43×** |

TSV：[`artifacts/mldsa{44,65,87}-sign-sim-matrix.tsv`](artifacts/)

### 4.3 Verify · A_SHARD

| 参数 | 基线 | ashard N=16 | 倍率 |
|------|-----:|------------:|-----:|
| 44 | **2088375** | **1612374** | **1.29×** |
| 65 | **3442180** | **2475604** | **1.39×** |
| 87 | **4918994** | **3353334** | **1.47×** |

TSV：[`artifacts/mldsa-ver-sim-all.tsv`](artifacts/mldsa-ver-sim-all.tsv)

## 5. 多核单用例可行性（明确结论）

| 维度 | 结论 |
|------|------|
| **正确性** | CPU ACVP 全绿；分片与基线同向量；**可行** |
| **SIM 性能** | KeyGen **强可行**（2.57–4.24×，K×L 越大越好）；Sign/Verify **弱–中可行**（1.28–1.47×） |
| **为何 Sign/Verify 倍率低** | Â Expand 可分片；**Body / Reject 环 / Verify 主体仍串行**；ACVP det Sign 常 κ=0，单核预计算仅 ~1.14×，多核再抬一点 |
| **交付候选默认** | KeyGen：`POLY+PREP N=16`；Sign/Verify：`A_SHARD=1 N=16` |
| **NPU** | **尚未实测**；SIM 为初步依据，上机以 **T_io** 为主、lean ΣTD 为辅 |

**一句话**：多核单用例在 F204 三参数 × 三算子上**正确性成立、SIM 有正收益**；KeyGen 应优先上机确认；Sign/Verify 预期中等加速，仍值得采点对照。

## 6. 上机实测准备（2026-10-30 就绪）

### 6.1 Host 已补 `[T_io]`

9 棵 `*-row-shard` / `*-a-shard` 的 NPU 路径：从首 launch 到 D2H 打印

`[T_io] us=… launches=… syncs=… shard=… async=0 graph=0 N=…`

（与 stable / `parse_tio_from_log.py` 同口径；分片路径 `shard=1`。）

### 6.2 测试脚本

| 入口 | 用途 |
|------|------|
| [`scripts/hidevlab/mldsa_shard_single_inst_npu.sh`](../../scripts/hidevlab/mldsa_shard_single_inst_npu.sh) | HiDevLab 直接跑 |
| [`scripts/cannlab/mldsa_shard_single_inst_npu.sh`](../../scripts/cannlab/mldsa_shard_single_inst_npu.sh) | CANNLab 包装（`ROOT=/mnt/workspace/ascendc`） |
| `bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard` | 同步 tip + 提交作业 |

默认矩阵：每参数 **base N=1**（flags=0）vs **shard N=16**（KeyGen POLY+PREP / Sign·Verify A_SHARD）；优先 KeyGen → Sign → Verify。主指标 **T_io**；`SKIP_LEAN=0` 时附 lean ΣTD。

### 6.3 手工单点（烟雾）

```bash
# 例：87 KeyGen 最优档 NPU
cd examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-87-row-shard
DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 MULTI_INST=16 \
  bash run.sh -r npu -v Ascend910B3
# 日志应含 [SUCCESS] 与 [T_io]
```

### 6.4 裁剪卡时

```bash
# 只跑 KeyGen 44+87（SIM 两端）
PS_LIST="44 87" OPS="keygen" NS_SHARD="16" \
  bash scripts/hidevlab/mldsa_shard_single_inst_npu.sh

# 全矩阵但跳过 msprof
SKIP_LEAN=1 bash scripts/cannlab/mldsa_shard_single_inst_npu.sh
```

## 7. 读法与下一刀

1. **KeyGen 收益最大**：ExpandA+PREP 吃核；87 达 SIM **4.24×**。  
2. **Sign/Verify Â-shard ~1.3–1.5×**：Body 仍串行；勿按核数线性外推。  
3. NPU：先确认正确性 + T_io 倍率是否贴近 SIM；再决定是否合入 stable。  
4. TODO `T-f203-204-reuse-f205`：F204 **SIM 收口完**；**待 NPU**；F203 同构另开。

## 8. 产物索引

- 本纪要 · KeyGen 44 详表  
- AGENT：`AGENT_HANDOFF.md` · TODO：`qa/TODO.md` · PR 分支 `cursor/fips205-internal-host-io`
