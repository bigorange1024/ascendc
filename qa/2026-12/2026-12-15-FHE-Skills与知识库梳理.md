# 2026-12-15 · FHE 可继承的 Skills 与知识库

**状态**：讨论稿（**未**改 `.cursor/skills/**`）  
**目的**：列出 **CKKS / 自举 / 昇腾** 能直接继承的操作规程和知识；无关内容不进这条阅读路径。  
**材料**：任务书 [`library/documents/昇腾NPU-CKKS自举任务书-20261126.txt`](../../library/documents/昇腾NPU-CKKS自举任务书-20261126.txt)、[`thirdparty/NiFHE-main/`](../../thirdparty/NiFHE-main/)、论文 [`library/documents/NPUFHE-Ascend-CKKS-2026.pdf`](../../library/documents/NPUFHE-Ascend-CKKS-2026.pdf)。

不新建 `domain-pqc`。PQC 仍留在原 Rule / notes；本页不整理、不迁移、不作为 FHE 包的一半。

---

## 1. FHE 默认要读的 Skill（现有文件，原样用）

| 顺序 | Skill | 继承什么 |
|------|--------|----------|
| 1 | `.cursor/rules/ascendc-development.mdc` 里 **与算法无关** 的段：中文注释、AscendC API 先查索引、CPU+SIM 双模式、已锁参数不擅自改、`examples/` 须 customspec | 写核纪律 |
| 2 | **`ascendc-engineering-notes`** | SU/VU/MU、MTE、PIPE、32B、CPU/SIM/NPU 分叉 |
| 3 | 仅当在 **本仓 `examples/`** 开 FHE 用例 | **`ascendc-impl-spec`** → **`pre-research`**（`$写方案$` / `【预研】` + `*-customspec.*`） |
| 4 | 仅当该用例要晋级 stable | **`ascendc-delivery`**（`#交付#` + baseline-registry） |
| 5 | 环境或看卡时 | **`vendor/cann-operator-env-config`**、**`vendor/npu-smi`** |
| 6 | 已有 profiling 产物要读时 | **`vendor/ascend-profiling-anomaly`** |

在 **NiFHE 树**里改内核：用第 1–2 项 + 下一节 NiFHE SOP。`pre-research` 的 `examples/` 门禁管不到 `thirdparty/`。

**`formal-method` 不进 FHE 默认链。** 现有能力图和闭包表是 ML-DSA / ML-KEM 台账，不是 CKKS 自举知识。以后若要为 FHE 单独立项方法论，再另开，不沿用现成 CT id。

---

## 2. FHE 默认要读的知识（真源）

### 2.1 平台（算法无关，自举同样要）

| 文件 | 继承点 |
|------|--------|
| [`docs/notes/ascendc-engineering-kb.md`](../../docs/notes/ascendc-engineering-kb.md) | 跨核 Wait/Set、半写表、假绿阶梯、开路径检查单 |
| [`docs/notes/ascendc-DataCopy与数据搬运知识库.md`](../../docs/notes/ascendc-DataCopy与数据搬运知识库.md) | MTE、32B block、标量 GM 写出 |
| [`docs/notes/ascendc-TQue与Pipe框架知识库.md`](../../docs/notes/ascendc-TQue与Pipe框架知识库.md) | TPipe / event |
| [`docs/notes/AscendC-CPU与SIM实现分叉开发指南.md`](../../docs/notes/AscendC-CPU与SIM实现分叉开发指南.md) | CPU / SIM 宏分叉 |
| [`docs/notes/AscendC-CAModel-SIM-funckey与单session约束知识库.md`](../../docs/notes/AscendC-CAModel-SIM-funckey与单session约束知识库.md) | SIM session / func_key |
| [`docs/notes/AscendC多环境运行纪要.md`](../../docs/notes/AscendC多环境运行纪要.md) | WSL / Cloud / 真机 |
| [`library/documents/CANN-AscendC算子开发接口参考-查阅索引.md`](../../library/documents/CANN-AscendC算子开发接口参考-查阅索引.md) | 调用 API 前查约束 |

### 2.2 CKKS / 自举（本任务材料）

| 文件 | 继承点 |
|------|--------|
| 任务书 txt | 目标是独立 CKKS 自举；流程 ModRaise → CoeffsToSlots → EvalMod → SlotsToCoeffs；精确宽整数模运算；NTT/布局可借鉴但 **小模数 PQC 核不能当 55/60 bit 实现** |
| [`thirdparty/NiFHE-main/README.md`](../../thirdparty/NiFHE-main/README.md) | CPU / CUDA / Ascend 同一引擎接口 |
| [`thirdparty/NiFHE-main/npu/README.md`](../../thirdparty/NiFHE-main/npu/README.md) | 910/950 构建、NTT stripe/tile、EvalMod 与环长、PIPE 事件、RegBase、对 CPU reference 逐 bit |
| [`thirdparty/NiFHE-main/python/nifhe/ckks/bootstrap.py`](../../thirdparty/NiFHE-main/python/nifhe/ckks/bootstrap.py) | 自举积木（不读私钥、ModRaise 抬密文） |
| [`thirdparty/NiFHE-main/gpu/cuda/src/CKKS/`](../../thirdparty/NiFHE-main/gpu/cuda/src/CKKS/) | GPU 执行顺序（`Bootstrap.cu` 等），对照 Ascend 时用 |
| NPUFHE 论文 | BO-NTT、Compact Shoup、CAPT；910B4 自举数字是论文口径，和任务书叙述分开记 |

NiFHE 改核检查：`npu/kernels/build.sh` → `npu/kernels/check.py -q`（对 CPU reference）。自举单测在 `python/tests/ckks/test_bootstrap*.py`。

---

## 3. 从平台经验收成的 FHE 用法（不回读 PQC 文）

这些是工程习惯，写在这里即可；**不要**再打开 ML-KEM / ML-DSA 笔记来「找例子」。

| 习惯 | 在 FHE 里怎么用 |
|------|-----------------|
| 中间量尽量留在更快存储 | RNS 多项式驻留、NTT 域累加（见 NiFHE `npu/README` Optimization history） |
| 同步只卡消费 pipe | 同文 Pipeline：`MTE2_V` / `V_MTE3` / `MTE3_MTE2`+`MTE3_V`；`vectorFence` 默认空，`-DNIFHE_STRICT_FENCES` 做对照 |
| 搬运与计算可重叠，语义不能变 | `check.py` 必须与改 pipeline 前 bit 一致 |
| 适配换 SoC 不自动等于单核变快 | 910 与 950 用同一输入、同一 CPU reference 做 A/B（`NIFHE_950_*` 基线开关） |
| 计时边界写死 | 设备完成同步与主机准备（密钥、校准、克隆）分开报；不把两种口径加成一个数 |
| 参数组是配置不是另一套栈 | 56-bit×2 与 30-bit×2 等 profile 在 NiFHE 里换配置，核对比时固定近似阶与 refresh 点 |

---

## 4. 不放入 FHE 阅读路径

下列与 CKKS 自举无关，做 FHE 时不加载、不摘录、不建包：

- ML-KEM / ML-DSA 选型、Tag5T、Gather 禁令、Ops12、44/65/87、ExpandA、拒采、KEM/DSA 探针与 `F203`/`F204` 优化文
- `docs/specs/opt-knowledge/kb-pqc-opt-*.yaml` 整库（条目是 PQC 算子推理）
- `docs/specs/capability-graph/`、现有 `closure-tables/T-MLDSA-*`
- cann/crypto 开源 playbook（另一条任务，不是自举知识）

---

## 5. 若以后要一个 FHE Skill 文件

只考虑 **一个** `domain-fhe`（或同名）：正文 = 本文 §1 加载顺序 + §2 路径 + §3 习惯。  
不配套 `domain-pqc`，也不做「PQC+FHE 共用 lattice 包」。落盘 `.cursor/skills/` 仍须你当次确认。

---

## 6. 子项目落点（2026-12-15）

CKKS / 自举代码不走 `examples/` 晋级。目录：[`ascend950-tests/test_fhe/`](../../ascend950-tests/test_fhe/INDEX.md)。

自举时优先阅读子项目内已归档的工作副本，不要从 PQC 的 `docs/specs/reasoning-graphs/rg-*-950.yaml` 开工：

- 知识库：[`ascend950-tests/test_fhe/docs/kb/fhe-950-知识库.md`](../../ascend950-tests/test_fhe/docs/kb/fhe-950-知识库.md)
- 知识图谱：[`ascend950-tests/test_fhe/docs/graphs/rg-fhe-ckks-bootstrap-950.yaml`](../../ascend950-tests/test_fhe/docs/graphs/rg-fhe-ckks-bootstrap-950.yaml)（`scripts/gen_bootstrap_rg.py` 生成，39 节点；三个开放问题：Q/P、EvalMod 系数、950 时延）

---

## 7. 逼近论文效果（2026-12-15 下午）

论文没有公开源码。公开检索只见到同作者的 AscendFHE 算子库，不是文中的 OpenFHE 集成系统。检索到此停止。

首要目标改为在 **950PR** 上理解并尽量逼近 NPUFHE 的三件优化（BO-NTT、Compact Shoup、CAPT）和整段自举效果。910B4 的 **0.95 s / 10.24 bit** 只作参照。热路径必须用 **RegTensor**，不把论文的 Cube INT8 矩阵 NTT 当 950 主路径。BO-NTT 改写成寄存器蝶形、边界才模恢复。

计划：[`ascend950-tests/test_fhe/docs/plans/950-自举阶段性计划.md`](../../ascend950-tests/test_fhe/docs/plans/950-自举阶段性计划.md)。推理图已补 `F-BO-NTT`、`F-COMPACT-SHOUP`、`F-CAPT`、`J-REGTENSOR-RECAST`，`rg_validate` 通过。

`git clone https://gitcode.com/cann/cannbot-skills.git` 本机返回 418。用户随后上传了 cannbot-skills 与 cannbot-knowledge 两份 zip，已解到 `thirdparty/`，不进 Git、不复制进 `.cursor/skills/`。

两仓搭配：skills 定 RegBase 写法（先读 `ops/ascendc-regbase-best-practice`），knowledge 用 `knowledge-query` 按平台 `950` 检索知识卡。本机索引 12323 张卡。已核对的硬约束写进计划第 0 节和推理图 `F-REGTENSOR-CONTRACT`：VL 256 字节、最多 32 个寄存器、寿命只在单个 VF 内；64 位用 `RegTraitNumTwo` 拆高低 32 位。

同日另收 cann/crypto 快照（`thirdparty/crypto-master/`，zip `95cca662`）。其 NTT 只作参考：dav-2201，单相 kernel N ≤256，大长度靠 four-step。不扩成 950 的 65536 点 RegTensor NTT，不把核搬进 `test_fhe`。图上记为 `F-CRYPTO-NTT-NOT-BASE`。

## 8. 评价标准（2026-12-15）

NiFHE 只供阅读，不作为评价标准。NTT 的通过线是 \(R_q\) 上的数学定义：端点为 \([0,q)\) 的规范剩余，INTT 回到原系数。自举用论文的最大绝对误差比特数。`check.py`、与 `ctx.ntt` 逐字相等、launch 次数都不进入通过线。

实验计划：[`ascend950-tests/test_fhe/docs/plans/950-自举实验计划.md`](../../ascend950-tests/test_fhe/docs/plans/950-自举实验计划.md)。复现图：[`rg-fhe-paper-repro-950.yaml`](../../ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml)。

## 9. 主控 / 编码分工（2026-12-15）

沿用 Encrypt 重建的搭配：主控写任务书、做验收、刷知识库和推理图、定下一刀；编码 subagent 按任务书实现并交 `FEEDBACK.md`。同时只派一个。主控不写核。

工作模式：[`ascend950-tests/test_fhe/docs/plans/950-自举工作模式.md`](../../ascend950-tests/test_fhe/docs/plans/950-自举工作模式.md)。

第一刀 **FHE-NTT-01**：Host 数学对照，\(N=65536\)，\(q=134348801\)。设备核留到对照程序交回之后。任务书：`ascend950-tests/test_fhe/ops/tasks/FHE-NTT-01/TASK.md`。

同日续：FHE-NTT-01 的 Host 对照通过。随后用户启动了 HiDevLab。`webide_start.sh` 在 2026-12-15 12:38（Asia/Singapore）失败：Tailscale 程序在，控制面返回 `invalid key: API key does not exist`，`hidevlab_ts` 退出码 13。日志里的 `rc=0` 是 `if !` 之后 `$?` 被冲掉，不是 up 成功。本会话 Secret 里的 `TAILSCALE_AUTHKEY` 前缀是 `tskey-auth`，探活被同一句拒绝。角色对调仍不生效。换 key 前不写设备核、不上 950。

## 10. FHE-NTT-01 验收与 FHE-NTT-02（计划 subagent）

FHE-NTT-01 的 `outcome` 是 PASS。对照脚本 `ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py`：\(N=65536\)，\(q=134348801\)，四条向量往返一致，正变换端点在 \([0,q)\)。主会话重跑该脚本，退出码 0。

`F-MATH-ORACLE` 在自举图 `docs/graphs/rg-fhe-ckks-bootstrap-950.yaml`。FHE-NTT-01 任务书的 `graph` 字段写成了复现图，节点实际不在那边。Host 对照已写入自举图该节点。复现图只在 `F-THREE-NUMS` 补一句，指向自举图，不另立同名节点。

用户尚未启动云主机。早先探活退出码 5 与 `invalid key` 不作为 subagent 连不上的结论。本机只有 CANN 9.0.0。910B 与这份 9.0.0 不是 950 通过。

FHE-NTT-02 只记录「云主机未启动、不写设备核」。\(N\) 保持 65536。角色对调先不生效。云主机启动后再探活，那时才决定由谁上机。
