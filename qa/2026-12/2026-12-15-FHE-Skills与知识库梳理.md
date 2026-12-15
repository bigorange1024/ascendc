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
- 知识图谱：[`ascend950-tests/test_fhe/docs/graphs/rg-fhe-ckks-bootstrap-950.yaml`](../../ascend950-tests/test_fhe/docs/graphs/rg-fhe-ckks-bootstrap-950.yaml)（`scripts/gen_bootstrap_rg.py` 生成，30 节点；三个开放问题：Q/P、EvalMod 系数、950 时延）
