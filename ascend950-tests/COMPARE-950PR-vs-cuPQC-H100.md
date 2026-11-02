# Ascend 950PR vs cuPQC@H100 — 批处理吞吐对照（2026-11-02）

> **范围**：Host API 批处理吞吐（ops/s）。**不是** 910B3 `ΣTD` / `T_pipe`；**禁止**写入 [`qa/pqc_operators_perf_by_route.md`](../qa/pqc_operators_perf_by_route.md)。  
> **950PR 实测**：HiDevLab `100.107.12.124` · **×1 NPU** Ascend950PR · CANN 9.1 · **权威源 = suite-all stamp `20261102-101604`**（144/144；与 [`PERF-950PR-2026-11-02.md`](PERF-950PR-2026-11-02.md) **同一 CSV**）。窄扫 `20261102-090700` 仅作历史冒烟，**不再**作主表数字。  
> **950PR 整机估算**：一台完整 950PR **服务器 = 8× NPU**；仅对 **Ascend 侧**做「单卡实测 ×8」线性外推（见 §假设）。  
> **cuPQC@H100**：分母 = NVIDIA 公开页在 **1× H100** 上报告的 batched 吞吐（见 **§2.3**）。主表只用 **Blog** 一版；产品页 / 会议 PDF 见 §2.2 备查。先前「整卡算力吃满 / full GPU」属**本仓推断**（来源未写）——已撤回。  
> **对照主栏**：Encaps768 / Sign65 / Verify65；读数 = suite-all **默认大 batch**（KEM **B=3584** · DSA Sign/Verify **B=4096**），与 PERF「对齐默认 B=…」旁注一致。

---

## 0. 对照口径（先读）

| 列 / 对照 | 含义 | ×N |
|-----------|------|----|
| **950PR×1 NPU** | 本仓 HiDevLab **单卡**实测 | 不外推 |
| **950PR×8 NPU estimate** | 一台 950PR **整机**（8 NPU 各跑同批处理）= ×1 ×8 | **仅 Ascend 侧**估算；整机未测 |
| **cuPQC on 1× H100** | NVIDIA 公开页 **单块 H100** 的 batched 吞吐（§2.3） | 公开原样引用，不外推 |

**两档对照（分母都是同一块 H100 · Blog；条件比率）：**

- **Comparison A**：`950PR×1 NPU` ÷ `1× H100`（卡对卡）。  
- **Comparison B**：`950PR×8 NPU estimate` ÷ `1× H100`（一机 8 NPU 估 vs 一块 H100）。

---

## 1. 指标定义

| 项 | 950PR（本仓实测） | cuPQC@**1× H100**（公开引用） |
|----|-------------------|-------------------------------|
| **KPI** | `ops/s = batch / (mean_host_api_us × 10⁻⁶)` | 原文：keygen / encaps / decaps / sign / verify **per second**（ops/s） |
| **计时边界** | 完整 Host API：打包、H2D、设备计算、同步、D2H、擦除；输入准备与 golden 比较在计时外 | **未公布**是否含 H2D/D2H；Blog 另述 cuPQC 可避免 host↔device 传消息 → 公开吞吐**可能**偏 device/amortized GPU（见 Source C「Amortized GPU Time」） |
| **warmups / iters** | `warmups=3` · `iterations=10`（`run-perf-950pr.sh`） | **未公布** |
| **对照参数** | ML-KEM-**768** Encaps · ML-DSA-**65** Sign / Verify | 同参数组（Blog / Product / 会议 PDF） |
| **默认大 batch（950）** | KEM Encaps **B=3584**；DSA Sign/Verify **B=4096** | 见 §2.3：Blog **未写** batch；会议 PDF：**KEM B=10⁶** · **DSA B=10⁵** |
| **硬件粒度** | ×1 NPU 实测；×8 仅为服务器估算 | 公开源写 **single / On … H100** → 按 **per-GPU** 解读 |

**950PR 选用读数规则**：优先 **文档默认大 batch** 上的 ops/s（近峰值）。Verify65 绝对值峰值在 B=1792（见脚注），对照表仍用 **B=4096** 与 Sign / tech note 对齐。

---

## 2. 数据来源

### 2.1 950PR×1 NPU 实测（权威列）

| 来源 | 路径 / 说明 |
|------|-------------|
| **HiDevLab suite-all（权威）** | `/opt/cursor/artifacts/hidevlab-950pr-perf-suite-all-20261102-101604/perf-suite-all.csv` · stamp `20261102-101604` · 144/144；**主表数值取此** |
| HiDevLab 窄扫（参考） | `/opt/cursor/artifacts/hidevlab-950pr-perf-20261102-090700/`；Encaps768@3584 1.605×10⁶ · Sign65@4096 1.710×10⁵ · Verify65@4096 5.374×10⁵（与 suite-all 偏差 **&lt;1%**） |
| 耐久摘要 | [`PERF-950PR-2026-11-02.md`](PERF-950PR-2026-11-02.md)（峰值主表 + 默认 B 旁注；COMPARE 用旁注那一档） |
| 第三方同口径 CSV | `thirdparty/ascend950-pqc-batch/Ascend-PQC/{ML-KEM/encaps,ML-DSA/sign,ML-DSA/verify}/results.csv`（与 tech note §12 一致；**非**本次 HiDevLab 扫点，作交叉印证） |
| Tech note | `/opt/cursor/artifacts/ascend950-pqc-docs/tech-note.txt` §12（**无** cuPQC 对照表 → 本文件新建） |

### 2.2 为何 cuPQC「有两版」？（不是本仓测了两遍）

NVIDIA **自己**在不同公开页上挂了**两套不完全相同**的 H100 吞吐数字。本仓**没有**跑 cuPQC；下表全是原文摘录。

#### 出处（URL · 日期）

| 标签 | URL | 可核实日期 | 角色 |
|------|-----|------------|------|
| **A · Blog** | https://developer.nvidia.com/blog/introducing-nvidia-cupqc-for-gpu-accelerated-post-quantum-cryptography/ | 文头 / WP JSON：**published 2024-12-03**（authors: Yarkin Doroz, Steven Reeves, Mark Wolf）；`modified` 另有 2025-08-28，但文中绝对吞吐仍是上线那套 9.3M / 1.0M / 5.7M | 技术博文，**有明确发表日** |
| **B · Product** | https://developer.nvidia.com/cupqc | 着陆页**不写**吞吐发表日。Wayback：URL 至少自 **2024-03** 起存在（早期曾写 Kyber768 27/22/20M）；Blog 同期存档多只留 143×/99×/84× 加速比。本仓 **2026-11-02** 抓到的现文是 **cuPQC-PK** 绝对吞吐 13.5M / 9.0M / 8.5M 与 Sign **0.6** / Verify 5.0M（对 EPYC） | 产品着陆页，**现文无日期戳** |
| **C · Conf. PDF** | https://na.eventscloud.com/file_uploads/933c1330805e495bea66a4e4b9e1d559_Day2-1620-NVIDIAAcceleratingPQCwithGPUs.pdf | 会议材料（Yarkin Doroz · Real World PQC Conf.）；页内给 batch，数值更近 Product | 会议 PDF |

**哪个更老（就「我们引用的那套绝对 ops/s」而言）：**

- **Blog（A）更老、且可钉日期**：**2024-12-03** 发表的绝对吞吐（9.3M Encaps / 1.0M Sign / 5.7M Verify）。  
- **Product（B）现文绝对吞吐更新、但无发表日**：与 Blog 不是同一套数（Sign 1.0M→0.6M 等），CPU 基线也换成 EPYC；只能标「着陆页现文（抓取 2026-11-02）」，**不能**反过来说 Product 数字比 Blog 更老。  
- 产品页 **URL** 比 Blog 早出现（2024-03），但那时写的是另一套 Kyber 营销数，**不是**今天表里的 ML-KEM/ML-DSA 行。

| 标签 | 硬件原文 | ML-KEM-768（KeyGen / Encaps / Decaps） | ML-DSA-65（KeyGen / Sign / Verify） |
|------|----------|----------------------------------------|--------------------------------------|
| **A · Blog**（**主表用** · 2024-12-03） | ML-KEM：***a single* NVIDIA **H100 SXM5** GPU**；ML-DSA：*an NVIDIA **H100** GPU* | 13.3M / **9.3M** / 8.0M /s | 6.5M / **1.0M** / **5.7M** /s |
| **B · Product**（备查 · 现文无日期） | ***On NVIDIA H100 GPU***（未写 SXM5 / 未写 batch） | 13.5M / **9.0M** / 8.5M /s | 6.5M / **0.6M\*** / **5.0M** /s |
| **C · Conf. PDF**（备查） | 表头 **NVIDIA H100 SXM5**；脚注 batch | 13.88 / **9.69** / 8.25 Mops/s（B=**1 000 000**） | 6.38 / **0.60** / **4.95** Mops/s（B=**100 000**） |

\*产品页原文写为 `0.6 sign/s`；同句另有 `6.5M keygen/s`、`5.0M verify/s` 及相对单核 EPYC「65×」加速，故按 **0.6M sign/s** 解读（与 Source C 的 0.60 一致）。

**数值差（摘要）：** Sign65 Blog **1.0M** vs Product **0.6M**；Verify 5.7M vs 5.0M；Encaps 9.3M vs 9.0M。CPU 加速比基线 Blog=i7-13700K、Product/Conf.=单核 EPYC 7313P → **不是同一对照实验**。Blog/Product 均未写 batch；仅 Conf. 写 KEM 10⁶ / DSA 10⁵。

**选用规则**：主对照表分母 **只取 Source A（Blog）**——唯一带发表日的绝对吞吐。B/C 留备查；若改用 Product，Sign Comp A 会从 ≈0.17× 变成 ≈0.28×，但 batch/计时仍未与本仓对齐。第三方 tech note **未**含 cuPQC 数字。

### 2.3 H100 / cuPQC 测量条件（核实；只写来源有的）

要核实的是：**这些吞吐是在什么算力条件下测的**（卡数、形态、batch、吞吐定义、是否多卡合计、是否声明满 SM），**不是**去猜「是不是单卡满算力」。

#### 已核实（有原文）

| 条件项 | 结论 | 依据 |
|--------|------|------|
| **GPU 数量** | **1× H100** | Blog：*Using a **single** NVIDIA H100 SXM5 GPU*（ML-KEM 段）；全文无 multi-GPU / DGX 表述。Product：*On NVIDIA H100 GPU*（单数）。Conf. PDF 表头同为 H100 SXM5，脚注只写 batch。 |
| **形态 SXM vs PCIe** | Blog ML-KEM / Conf. PDF：**H100 SXM5**。Product 与 Blog ML-DSA 句：**只写 H100**，**未**写 SXM 或 PCIe。 | 同上三源。**不能**把 Product 数字自动标成 SXM5，除非另有出处。 |
| **参数组** | ML-KEM-**768**；ML-DSA-**65**（本表用到的 Encaps / Sign / Verify） | Blog、Product、Conf. PDF 均点名。 |
| **吞吐定义** | **operations per second**（keygen / encaps / decaps / sign / verify） | Blog：*million … per second*；Product：`keygen/s`、`encap/s`、…；Conf. PDF：*Operations/sec (in Millions)* + *Amortized GPU Time*。 |
| **报告粒度** | **per-GPU**（单卡报告值） | 「single / On H100」+ 无 aggregate / node 措辞。 |
| **是否 batched** | **是** | 三源均写 batched。 |
| **Batch 大小** | Blog / Product：**未写**。Conf. PDF：**ML-KEM B = 1 000 000**；**ML-DSA B = 100 000**。 | Conf. PDF 是目前找到的**唯一**写明 H100 batch 的 NVIDIA 一级材料；数值更接近 Product。 |
| **CPU 对照基线**（仅理解加速比，非本表分母） | Blog：i7-13700K；Product / Conf.：单核 EPYC 7313P | 加速比不可混读。 |

#### 未声明 / 未知（来源未写 → 禁止当成事实）

| 条件项 | 状态 |
|--------|------|
| **Full SM utilization / 「整卡算力吃满」** | **未声明**。先前本仓写「整卡吃满」= **推断，已撤回**。 |
| **Concurrent CUDA streams** | **未声明**。 |
| **PCIe H100 是否也能跑出同数** | **未知**。 |
| **计时是否含 H2D/D2H / Host API** | **未对齐说明**。Conf. PDF 用 *Amortized GPU Time*；与本仓 Host API 边界**可能不同**。 |
| **warmups / iterations / 时钟 / 功耗墙** | **未公布**。 |
| **DSA 消息长度** | **未公布**（本仓默认 64B）。 |
| **Blog 9.3M Encaps 对应的精确 batch** | **未知**（不能把 Conf. 的 10⁶ 直接安到 Blog 行上）。 |
| **库版本 / cuPQC SDK 版本** | Blog 与 Product/Conf. **可能不同**。 |

#### 表述裁定

| 表述 | 是否站得住 |
|------|------------|
| 分母是 **1× H100** | **支持**（Blog *single*；Product 单数 *On … H100*）。 |
| Blog 主数字测在 **H100 SXM5** | **支持**（ML-KEM 段原文）；ML-DSA 段只写 H100，稍弱但仍同文。 |
| 「**整卡算力吃满** / full-chip」 | **不支持**（来源未写）→ 已删除。 |
| 「与 950 默认 B=3584/4096 同 batch」 | **不支持**；Conf. PDF 给出 **大得多** 的 batch（10⁶ / 10⁵）。 |

---

## 3. 主对照表（默认大 batch · 分母 = Blog）

单位：**ops/s**。比率 = `950 列 / cuPQC@1×H100 (Blog)`（>1 表示 950 侧更快）。  
**条件比率**：仅在 §2.3 已核实条件下解读；**不是**同 harness / 同 batch / 同计时边界的严格对拍。

| 算子 | 950PR×1 NPU（实测） | batch | 950PR×8 NPU estimate (=×8) | cuPQC **1× H100** (Blog)† | Comp A：×1/Blog | Comp B：×8估/Blog |
|------|--------------------:|------:|---------------------------:|-------------------------:|----------------:|------------------:|
| ML-KEM Encaps **768** | **1.612×10⁶** | 3584 | **1.289×10⁷** | 9.3×10⁶ | **0.17×**§ | **1.39×**§ |
| ML-DSA Sign **65** | **1.708×10⁵** | 4096 | **1.366×10⁶** | 1.0×10⁶ | **0.17×**§ | **1.37×**§ |
| ML-DSA Verify **65** | **5.393×10⁵** | 4096 | **4.315×10⁶** | 5.7×10⁶ | **0.095×**§ | **0.76×**§ |

脚注：

- † **Source A · Blog**：*single* H100 **SXM5** · batched · ML-KEM-768 / ML-DSA-65 · ops/s；**batch 未写**；**未写** full-SM / streams。Product / Conf. 数字见 §2.2，**不**进本表。  
- § **条件比率**：950 = Host API @ B=3584/4096（suite-all `20261102-101604`）；H100 = vendor batched（Blog 未知 B；Conf. 旁证 B≃10⁶/10⁵）。  
- **与 PERF 对齐**：×1 列 = PERF「对齐默认 B=…」档（Encaps768 默认 B 即峰值；Sign65 / Verify65 峰值在 B=1792）。  
- Sign65：表内 **B=4096 = 1.708×10⁵**；峰值 **1.715×10⁵** @ B=**1792**。  
- Verify65：表内 **B=4096 = 5.393×10⁵**；峰值 **5.832×10⁵** @ B=**1792**（若用峰值则 Comp B ≈ **0.82×**）。  
- 窄扫 `090700` 同点：1.605×10⁶ / 1.710×10⁵ / 5.374×10⁵（偏差 **&lt;1%**）。  
- 第三方 CSV @同 batch：Encaps768 1.609×10⁶ · Sign65 1.701×10⁵ · Verify65 5.412×10⁵。

### 3.1 反向读数（1× H100 Blog ÷ 950；同为条件比率）

| 算子 | Blog ÷ ×1 NPU | Blog ÷ ×8估 |
|------|--------------:|------------:|
| Encaps768 | **5.8×**§ | 0.72×§（950 估更快） |
| Sign65 | **5.9×**§ | 0.73×§ |
| Verify65 @4096 | **10.6×**§ | **1.32×**§（H100 仍快） |

若改用 Product 作分母（备查，不进主表）：Encaps Blog÷×1 ≈5.8× → Product÷×1 ≈5.6×；Sign 5.9× → **3.5×**；Verify 10.6× → 9.3×。

---

## 4. 假设与 Caveats（必读）

1. **仅 Ascend 侧做 ×8**：`950PR×8 NPU estimate = 单卡实测 ×8`，对应「一台 950PR 服务器 8 张 NPU、各跑独立批处理」的**线性外推**。假设无 PCIe/host 排队、无跨卡同步、无多进程抢同一 Host/网卡。完整 8 NPU 机**未测**；真实整机可能显著低于 ×8。  
2. **测试环境是 ×1 NPU**；「×8」列全部标 **estimate**。  
3. **H100 分母 = 1× GPU（已核实）**。公开源支持 *single H100 (SXM5)* + batched ops/s；**不支持**把「满 SM / full chip」写成事实。  
4. **两档对照**：Comp A = 1 NPU vs 1 H100；Comp B = 8 NPU 服务器估 vs 同一块 1 H100。比率标 **§条件**。  
5. **参数对齐**：仅 Encaps**768** / Sign**65** / Verify**65**。其它算子见 suite-all / PERF。  
6. **API / batch / 消息长度**：950 为 Host API + DSA 默认 64B；cuPQC Blog **未给** batch，Conf. PDF 给 **B=10⁶ / 10⁵** —— 与 950 的 3584/4096 **差两个数量级**。比率是 **粗粒度量级对照**。  
7. **cuPQC 多页数字**：Blog ≠ Product（尤其 Sign）；主表只引 Blog，避免双分母。详见 §2.2。  
8. **Tech note 无 cuPQC 表**：本文件为仓库内正式对照入口。  
9. **suite-all 权威**：主表三算子 = stamp `20261102-101604` 默认大 batch（与 PERF 同源）。

---

## 5. 一句话结论（相对 Blog · 1× H100 · 条件比率）

- **Comp A（×1 NPU vs 1× H100）**：Encaps768 / Sign65 约 **0.17×**（H100 约 **5.8–5.9×**）；Verify65@4096 约 **0.095×**（H100 约 **11×**）。  
- **Comp B（×8 NPU 估 vs 1× H100）**：Encaps / Sign 约 **1.4×**（估超 H100）；Verify 约 **0.76×**（仍略低于 H100）。  
- Comp B 的「整机优势」**完全依赖** Ascend 侧线性扩展假设。  
- **测量条件**：分母 **1× H100** 成立；「整卡算力吃满」**不成立（来源未写）**；H100 batch 仅 Conf. PDF 写明（KEM 10⁶ / DSA 10⁵），Blog 主数字的 batch **仍未知**。

---

## 6. 修订记录

| 日期 | 变更 |
|------|------|
| 2026-11-02 | 初版：HiDevLab 窄扫三算子 + Ascend ×8 估算 + NVIDIA Blog/Product 引用 |
| 2026-11-02 | 口径修正：H100 = **1× GPU**；列名 950PR×1 / ×8估 / cuPQC@1×H100 |
| 2026-11-02 | 测量条件核实：§2.3；Conf. PDF；撤回「整卡吃满」；条件比率 |
| 2026-11-02 | 与 PERF 对齐：suite-all `20261102-101604` 默认大 batch |
| 2026-11-02 | 删去反复「不是 8×H100」类措辞；主表 cuPQC **只留 Blog**；§2.2 说明 NVIDIA Blog/Product 两版公开数差异 |
| 2026-11-02 | §2.2 补出处：Blog **2024-12-03**（WP JSON）；Product URL 自 2024-03 有存档但现文绝对吞吐无日期、相对 Blog **更新**；明确「引用的绝对 ops/s」Blog 更老 |
