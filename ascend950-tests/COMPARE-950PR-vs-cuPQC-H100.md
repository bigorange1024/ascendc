# Ascend 950PR vs cuPQC@H100 — 批处理吞吐对照（2026-11-02）

> **范围**：Host API 批处理吞吐（ops/s）。**不是** 910B3 `ΣTD` / `T_pipe`；**禁止**写入 [`qa/pqc_operators_perf_by_route.md`](../qa/pqc_operators_perf_by_route.md)。  
> **950PR 实测**：HiDevLab `100.107.12.124` · **×1 NPU** Ascend950PR · CANN 9.1 · **权威源 = suite-all stamp `20261102-101604`**（144/144；与 [`PERF-950PR-2026-11-02.md`](PERF-950PR-2026-11-02.md) **同一 CSV**）。窄扫 `20261102-090700` 仅作历史冒烟，**不再**作主表数字。  
> **950PR 整机估算**：一台完整 950PR **服务器 = 8× NPU**；仅对 **Ascend 侧**做「单卡实测 ×8」线性外推（见 §假设）。  
> **cuPQC@H100**：分母 = NVIDIA **官方产品页** [`developer.nvidia.com/cupqc`](https://developer.nvidia.com/cupqc) 报告的 **H100** batched 吞吐（见 **§2.2–2.3**）。Blog / 会议 PDF 仅备查。先前「整卡算力吃满 / full GPU」属**本仓推断**（来源未写）——已撤回。  
> **对照主栏**：Product 页公布的 **ML-KEM-768 全套 3 算子 + ML-DSA-65 全套 3 算子**（共 6 行）。读数 = suite-all **默认大 batch**（KEM/DSA-KeyGen **B=3584** · DSA Sign/Verify **B=4096**）。512/1024/44/87 等 Product **未公布** → 不进本表（见 PERF）。

---

## 0. 对照口径（先读）

| 列 / 对照 | 含义 | ×N |
|-----------|------|----|
| **950PR×1 NPU** | 本仓 HiDevLab **单卡**实测 | 不外推 |
| **950PR×8 NPU estimate** | 一台 950PR **整机**（8 NPU 各跑同批处理）= ×1 ×8 | **仅 Ascend 侧**估算；整机未测 |
| **cuPQC@H100** | NVIDIA **产品页** **H100** batched 吞吐（§2.3；原文 *On NVIDIA H100 GPU*） | 公开原样引用，不外推 |

**两档相对吞吐（分母都是 Product 页 H100；>1 表示 Ascend 侧更快）：**

- **950×1 相对吞吐** = `Ascend950PR 单卡实测 ops/s` ÷ `cuPQC@H100 ops/s`  
- **整机估算相对吞吐** = `Ascend950PR 八卡线性估算 ops/s（= 单卡 ×8）` ÷ `cuPQC@H100 ops/s`  

两档都不是同 harness / 同 batch / 同计时边界下的严格对拍，只在 §2.3 已核实的公开条件下解读。

---

## 1. 指标定义

| 项 | 950PR（本仓实测） | cuPQC@**H100**（公开引用） |
|----|-------------------|-------------------------------|
| **KPI** | `ops/s = batch / (mean_host_api_us × 10⁻⁶)` | 原文：keygen / encaps / decaps / sign / verify **per second**（ops/s） |
| **计时边界** | 完整 Host API：打包、H2D、设备计算、同步、D2H、擦除；输入准备与 golden 比较在计时外 | **未公布**是否含 H2D/D2H；Blog 另述 cuPQC 可避免 host↔device 传消息 → 公开吞吐**可能**偏 device/amortized GPU（见 Source C「Amortized GPU Time」） |
| **warmups / iters** | `warmups=3` · `iterations=10`（`run-perf-950pr.sh`） | **未公布** |
| **对照参数** | ML-KEM-**768** KeyGen/Encaps/Decaps · ML-DSA-**65** KeyGen/Sign/Verify | 与 Product 页公布集合一致 |
| **默认大 batch（950）** | KEM Encaps **B=3584**；DSA Sign/Verify **B=4096** | Product / Blog：**未写** batch；会议 PDF：**KEM B=10⁶** · **DSA B=10⁵**（数值更近 Product） |
| **硬件粒度** | ×1 NPU 实测；×8 仅为服务器估算 | Product 原文 *On NVIDIA H100 GPU*（公开引用，本表列名只写 **H100**） |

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

### 2.2 cuPQC 公开数字（主分母 = 官方产品页）

本仓**没有**跑 cuPQC。NVIDIA 在产品页与技术博文上挂过**不完全相同**的 H100 吞吐；按仓库口径，**官方产品页更权威**（持续维护的产品数据入口），主表只引它。

#### 出处（URL · 日期）

| 标签 | URL | 可核实日期 | 角色 |
|------|-----|------------|------|
| **B · Product**（**主表用**） | https://developer.nvidia.com/cupqc | 着陆页**不写**吞吐发表日。本仓 **2026-11-02** 抓取现文：**cuPQC-PK** · On NVIDIA H100 · Encaps **9.0M** / Sign **0.6M\*** / Verify **5.0M**（对单核 EPYC 7313P）。Wayback：URL 至少自 **2024-03** 起存在（早期曾写 Kyber768 营销数，非本表） | **官方产品页** |
| **A · Blog**（备查） | https://developer.nvidia.com/blog/introducing-nvidia-cupqc-for-gpu-accelerated-post-quantum-cryptography/ | 文头 / WP JSON：**published 2024-12-03**；绝对吞吐 9.3M / 1.0M / 5.7M（对 i7-13700K） | 技术博文（有发表日，但**不是**现行产品页数字） |
| **C · Conf. PDF**（备查） | https://na.eventscloud.com/file_uploads/933c1330805e495bea66a4e4b9e1d559_Day2-1620-NVIDIAAcceleratingPQCwithGPUs.pdf | 会议材料（Yarkin Doroz）；页内给 batch，数值更近 Product | 会议 PDF |

**参数组覆盖（功能 vs 吞吐数字）：**

| 来源 | 声称支持的参数组 | **实际公布 ops/s 的参数组** |
|------|------------------|-----------------------------|
| **Product** | 文案写支持 ML-KEM-**512/768/1024** 与 ML-DSA-**44/65/87** | **只有** ML-KEM-**768**（KeyGen/Encaps/Decaps）+ ML-DSA-**65**（KeyGen/Sign/Verify） |
| **Blog** | 性能段只点名 768 / 65（未列 512/1024/44/87） | **同样只有** ML-KEM-**768** + ML-DSA-**65** |
| **Conf. PDF** | 同左（表为 768 / 65） | **同样只有** 768 + 65（另给 batch） |

→ 官网与 Blog **都没有**给出 512/1024/44/87 的 H100 吞吐；COMPARE 也只能对到 **768 + 65** 共 6 算子。其它参数组见 PERF，**不**与 cuPQC 硬比。

**新旧关系（事实，不改变选用）：** Blog 绝对 ops/s **发表更早**（2024-12-03）；Product 现文绝对吞吐**无日期戳**、与 Blog 不同（尤其 Sign），视为官方站**现行**公开数。主表按**权威性**选 Product，不按「谁发表更早」。

| 标签 | 硬件原文 | ML-KEM-768（KeyGen / Encaps / Decaps） | ML-DSA-65（KeyGen / Sign / Verify） |
|------|----------|----------------------------------------|--------------------------------------|
| **B · Product**（**主表**） | ***On NVIDIA H100 GPU***（未写 SXM5 / 未写 batch） | 13.5M / **9.0M** / 8.5M /s | 6.5M / **6.0×10⁵\*** / **5.0M** /s |
| **A · Blog**（备查 · 2024-12-03） | ML-KEM：***a single* NVIDIA **H100 SXM5** GPU**；ML-DSA：*an NVIDIA **H100** GPU* | 13.3M / **9.3M** / 8.0M /s | 6.5M / **1.0M** / **5.7M** /s |
| **C · Conf. PDF**（备查） | 表头 **NVIDIA H100 SXM5**；脚注 batch | 13.88 / **9.69** / 8.25 Mops/s（B=**1 000 000**） | 6.38 / **0.60** / **4.95** Mops/s（B=**100 000**） |

\*产品页原文写为 `0.6 sign/s`；同句另有 `6.5M keygen/s`、`5.0M verify/s` 及相对单核 EPYC「65×」加速，故按 **6.0×10⁵** sign/s 入表（与 Source C 的 0.60 Mops/s 一致）。勿写成 `0.6×10⁶`。

**备注（推测，非原文标注）**

| 观察 | 推测 |
|------|------|
| Product 与 Blog 绝对值：KEM 三算子差约 **1–6%**，DSA KeyGen **相同**，Verify 差约 **12%**；仅 Sign 差约 **40%**（Product/Conf ≈ Blog×0.6） | 官网吞吐与 Blog **同档**，大概率也是 **单块 H100** 上的 batched 结果，而不是 DGX/HGX **整机多卡加总**（整机若线性吃满约 ×4/×8，会差一个数量级，对不上） |
| Blog ML-KEM 写明 *a single NVIDIA **H100 SXM5** GPU*；Conf. 表头亦为 SXM5，且 Sign **0.60** 贴 Product | Product 形态 **很可能也是 SXM5**；但产品页只写 *H100 GPU*、**未写** SXM/PCIe → 表头仍只标 **H100**，SXM5 仅作备注推测 |
| Sign 单独偏矮 | 更像改版 / 口径 / 实现版本差异，**不像**换了「1 卡 → 整机」硬件档 |

**选用规则**：主对照表分母 **只取 Source B（Product 官方页）**。Blog / Conf. 留备查（Conf. 可补 batch 旁证）。第三方 tech note **未**含 cuPQC 数字。

### 2.3 H100 / cuPQC 测量条件（核实；只写来源有的）

要核实的是：**这些吞吐是在什么算力条件下测的**（卡数、形态、batch、吞吐定义、是否多卡合计、是否声明满 SM）。

#### 已核实（有原文）

| 条件项 | 结论 | 依据 |
|--------|------|------|
| **GPU 数量** | **1× H100** | Product：*On NVIDIA H100 GPU*（单数）。Blog：*Using a **single** NVIDIA H100 SXM5 GPU*。Conf. PDF 表头 H100 SXM5，无多卡。 |
| **形态 SXM vs PCIe** | Blog ML-KEM / Conf.：**H100 SXM5**。**Product 只写 H100**，未写 SXM/PCIe → 主表分母**不能**自动标成 SXM5。 | 同上。 |
| **参数组** | ML-KEM-**768**；ML-DSA-**65** | 三源均点名。 |
| **吞吐定义** | **operations per second** | Product：`keygen/s`、`encap/s`、…；Blog / Conf. 同义。 |
| **报告粒度** | **per-GPU** | 「On H100 / single」+ 无 aggregate / node。 |
| **是否 batched** | **是** | 三源均写 batched。 |
| **Batch 大小** | Product / Blog：**未写**。Conf.：**KEM B=1 000 000** · **DSA B=100 000**（数值更近 Product）。 | Conf. 是目前唯一写明 H100 batch 的 NVIDIA 一级材料。 |
| **CPU 对照基线**（仅理解加速比，非本表分母） | Product / Conf.：单核 **AMD EPYC 7313P**；Blog：i7-13700K | 加速比不可混读。 |

#### 未声明 / 未知（来源未写 → 禁止当成事实）

| 条件项 | 状态 |
|--------|------|
| **Full SM utilization / 「整卡算力吃满」** | **未声明**。先前本仓写「整卡吃满」= **推断，已撤回**。 |
| **Concurrent CUDA streams** | **未声明**。 |
| **PCIe H100 是否也能跑出同数** | **未知**。 |
| **计时是否含 H2D/D2H / Host API** | **未对齐说明**。Conf. PDF 用 *Amortized GPU Time*；与本仓 Host API 边界**可能不同**。 |
| **warmups / iterations / 时钟 / 功耗墙** | **未公布**。 |
| **DSA 消息长度** | **未公布**（本仓默认 64B）。 |
| **Product 9.0M Encaps 对应的精确 batch** | **未知**（Conf. 的 10⁶ 只能作旁证，不能直接安到 Product 行上）。 |
| **库版本 / cuPQC SDK 版本** | Product 现文写 **cuPQC-PK**；与 Blog 时期 **可能不同**。 |
| **Product 现文绝对吞吐的换页日期** | **未知**（页无 changelog；Wayback 后期多为空壳/JS）。 |

#### 表述裁定

| 表述 | 是否站得住 |
|------|------------|
| 分母写 **H100**（Product 原文 *On … H100 GPU*） | **支持**；表侧**不必**再叠「单卡/单数」。 |
| Product 数字测在 **H100 SXM5** | **不支持自动标注**（Product 只写 H100）。**推测可写进备注**：与 Blog/Conf. 同档且 Blog/Conf. 为 SXM5。 |
| Product = DGX/HGX **整机多卡加总** | **很不像**（与 Blog 单卡差仅约 0–12%，Sign 约 40%；整机线性加总会差约 ×4/×8）。 |
| 「**整卡算力吃满** / full-chip」 | **不支持**（来源未写）→ 已删除。 |
| 「与 950 默认 B=3584/4096 同 batch」 | **不支持**；Conf. 旁证 batch 大得多（10⁶ / 10⁵）。 |

---

## 3. 主对照表（默认大 batch · 分母 = Product · 6 算子）

单位：**ops/s**。相对吞吐列 = Ascend 侧 ÷ cuPQC@H100（Product）；**>1 表示 Ascend 侧更快**。  
解读前提见 §2.3（非同 harness / 同 batch / 同计时边界的严格对拍）。

> **为何曾只有 3 行**：COMPARE 初版跟着窄扫冒烟（Encaps768+Sign65+Verify65）写。Product 页实际公布的是 **KEM-768 与 DSA-65 各 3 个算子**；suite-all 也已齐 → 主表扩为下表 **6 行**。其它安全级数（512/1024/44/87）Product **无公开数**，故不硬比。

| 算子 | Ascend950PR 单卡实测 | batch | Ascend950PR 八卡线性估算 | cuPQC H100（Product）† | 950×1 相对吞吐（÷ H100） | 整机估算相对吞吐（950×8估 ÷ H100） |
|------|---------------------:|------:|-------------------------:|-----------------------:|-------------------------:|----------------------------------:|
| ML-KEM KeyGen **768** | **1.418×10⁶** | 3584 | **1.134×10⁷** | 1.35×10⁷ | **0.11×**§ | **0.84×**§ |
| ML-KEM Encaps **768** | **1.612×10⁶** | 3584 | **1.289×10⁷** | 9.0×10⁶ | **0.18×**§ | **1.43×**§ |
| ML-KEM Decaps **768** | **1.096×10⁶** | 3584 | **8.768×10⁶** | 8.5×10⁶ | **0.13×**§ | **1.03×**§ |
| ML-DSA KeyGen **65** | **7.151×10⁵** | 3584 | **5.721×10⁶** | 6.5×10⁶ | **0.11×**§ | **0.88×**§ |
| ML-DSA Sign **65** | **1.708×10⁵** | 4096 | **1.366×10⁶** | 6.0×10⁵\* | **0.28×**§ | **2.28×**§ |
| ML-DSA Verify **65** | **5.393×10⁵** | 4096 | **4.315×10⁶** | 5.0×10⁶ | **0.11×**§ | **0.86×**§ |

脚注：

- † **NVIDIA 官方产品页**（https://developer.nvidia.com/cupqc · 抓取 2026-11-02）：*On NVIDIA H100 GPU* · cuPQC-PK · batched · ML-KEM-768 / ML-DSA-65；**batch 未写**；**未写** SXM/PCIe、full-SM / streams。列名只写 **H100**。与 Blog/Conf. 绝对值同档 → **推测**亦为单块 H100（或近 SXM5），**非**整机多卡加总；详见 §2.2 备注。  
- \* Product 原文写 `0.6 sign/s`；同句有 `6.5M keygen/s`、`5.0M verify/s` 及相对 EPYC「65×」，按 **6.0×10⁵** sign/s 入表（与 Conf. 0.60 Mops/s 一致）。勿写成 `0.6×10⁶`。  
- § 相对吞吐的分子：950 = Host API @ 默认大 batch（suite-all `20261102-101604`）；分母：Product 页 H100 batched ops/s（未知 B；Conf. 旁证 B≃10⁶/10⁵）。  
- **与 PERF 对齐**：Ascend 单卡列取默认大 batch。KEM 三算子与 DSA KeyGen 默认 B 即峰值；Sign65 / Verify65 峰值在 B=1792（表内仍用 B=4096）。  
- Sign65：Ascend 表内 **1.708×10⁵** @4096；峰值 **1.715×10⁵** @1792。  
- Verify65：表内 **5.393×10⁵** @4096；峰值 **5.832×10⁵** @1792（若用峰值则「整机估算相对吞吐」≈ **0.93×**）。

### 3.1 反向读数（H100 相对 Ascend 快多少）

| 算子 | H100 ÷ Ascend×1 | H100 ÷ Ascend×8估 |
|------|-------------------:|-----------------------:|
| KeyGen768 | **9.5×**§ | **1.19×**§ |
| Encaps768 | **5.6×**§ | 0.70×§（八卡估算已超过 H100） |
| Decaps768 | **7.8×**§ | 0.97×§ |
| KeyGen65 | **9.1×**§ | **1.14×**§ |
| Sign65 | **3.5×**§ | 0.44×§ |
| Verify65 @4096 | **9.3×**§ | **1.16×**§ |

### 3.2 batch 差两个数量级时，怎样算「比较公平」？

**事实口径**

| 侧 | batch 现状 |
|----|------------|
| Ascend950PR（本仓） | 默认大 batch = KEM/DSA-KeyGen **3584**、DSA Sign/Verify **4096**；suite-all 最大扫到这些点（不是硬件硬上限的证明，只是当前 harness 默认扫点） |
| NVIDIA Product / Blog | **未写** batch |
| NVIDIA Conf. PDF（旁证） | ML-KEM **B=1 000 000** · ML-DSA **B=100 000**（「百万级」主要指这里，且数值更近 Product） |

→ 主表是 **不同 batch 量级** 下的粗对照，**不是**同 batch 公平赛。把 950 的 ops/s 按 `10⁶/4096` 线性放大去追 cuPQC —— **禁止**（没有物理依据）。

**suite-all 已给出的饱和信号（为何「再加大 batch」未必能追平）**

| 算子 | B 从次大 → 默认大 | ops/s 变化 | 解读 |
|------|-------------------|------------|------|
| Encaps768 | 1792 → 3584 | +10.6% | 仍略涨，可能还有一点余量 |
| KeyGen768 / Decaps768 / KeyGen65 | → 3584 | +5–8% | 接近平台期 |
| Sign65 | 1792 → 4096 | **−0.4%** | **已饱和/略降** |
| Verify65 | 1792 → 4096 | **−7.5%** | **已过峰**（峰在 1792） |

在 Host API 口径下，Sign/Verify 增大到百万级 **几乎不可能**靠 batch  alone 把吞吐抬一个数量级；KEM 或许还能再挤一点，但要实证。

**更公平的比法（按推荐顺序）**

| 优先级 | 做法 | 公平性 | 现状 |
|--------|------|--------|------|
| **1. 同侧同 harness 对齐 batch** | 自备 H100，用 cuPQC 在 **B=4096** 与 **B=10⁵/10⁶** 各测一档 Host API（或与公开计时边界对齐的口径）；950 维持现扫点。两边都有「小 batch + 大 batch」曲线后再比 | **最高** | **未做**（本仓无 H100/cuPQC） |
| **2. 950 大 batch 探顶** | 在显存/Host 内存允许下扫 `8192 … 65536 … 1e5 …`（以至挑战 10⁶）；看 ops/s 是否继续涨、在何处 OOM | **高**（至少把「我们 batch 太小」证伪或证实） | **未做**；可用 `BATCHES=... run-perf-950pr.sh` |
| **3. 平台期对平台期** | 不纠结单点 B，而比 **饱和吞吐**（曲线平台）：950 用已接近平台的读数；cuPQC 用其公开峰值（旁证为大 B） | **中**（仍跨计时边界） | **主表现况近似此档**；Sign/Verify 尤其合适 |
| **4. 单次成本** | 报 `µs/op = mean_host_api_us / batch`（或 H100 的 `1e6/ops_s` µs/op），与 ops/s 并列 | **中**（同一套数换单位） | 可由主表直接换算，不改结论量级 |
| **5. 禁止的伪公平** | 按 batch 比例外推 950；或把 Conf. 的 10⁶ 安到 Product 行上再假装同 B | — | **不做** |

**若只做一件事**：优先 **§1（H100 上测 B=4096 的 cuPQC）** 或 **§2（950 大 batch 探顶）**。没有其中之一，主表应继续标明「粗粒度 / 不同 batch」，不能自称同条件公平对拍。

---

## 4. 假设与 Caveats（必读）

1. **仅 Ascend 侧做 ×8**：`950PR×8 NPU estimate = 单卡实测 ×8`，对应「一台 950PR 服务器 8 张 NPU、各跑独立批处理」的**线性外推**。假设无 PCIe/host 排队、无跨卡同步、无多进程抢同一 Host/网卡。完整 8 NPU 机**未测**；真实整机可能显著低于 ×8。  
2. **测试环境是 ×1 NPU**；「×8」列全部标 **estimate**。  
3. **H100 分母**：Product 原文 *On NVIDIA H100 GPU* + batched ops/s；表侧列名只写 **H100**。**不支持**把「满 SM / full chip」写成事实；Product **未**写 SXM5。  
4. **两档相对吞吐**：950×1 相对吞吐 = Ascend 单卡实测 ÷ cuPQC@H100；整机估算相对吞吐 = Ascend×8 线性估算 ÷ 同一 H100 分母。解读前提见 §2.3。  
5. **参数对齐**：主表 = Product 已公布的 **KEM-768 ×3 + DSA-65 ×3**。其它安全级数见 suite-all / PERF，**不**与未公布的 cuPQC 数硬比。  
6. **API / batch / 消息长度**：950 为 Host API + DSA 默认 64B；Product **未给** batch，Conf. PDF 旁证 **B=10⁶ / 10⁵** —— 与 950 的 3584/4096 **差两个数量级**。相对吞吐是 **粗粒度量级对照**；更公平比法见 **§3.2**（禁止按 batch 比例外推）。  
7. **cuPQC 主分母 = 官方 Product 页**；Blog 发表更早但数字不同（尤其 Sign），仅备查。详见 §2.2。  
8. **Tech note 无 cuPQC 表**：本文件为仓库内正式对照入口。  
9. **suite-all 权威**：主表 6 算子 = stamp `20261102-101604` 默认大 batch（与 PERF 同源）。  
10. **Product 页可改**：无 changelog；复现时需记录抓取日（本表：2026-11-02）。

---

## 5. 一句话结论（相对 Product 页 H100 · 6 算子）

- **950×1 相对吞吐（÷ H100）**：Ascend 单卡均低于 H100。大致：Sign65 ≈ **0.28×**（最接近）；Encaps768 ≈ **0.18×**；Decaps768 ≈ **0.13×**；KeyGen768 / KeyGen65 / Verify65 ≈ **0.11×**。  
- **整机估算相对吞吐（950×8估 ÷ H100）**：Sign ≈ **2.28×**、Encaps ≈ **1.43×**、Decaps ≈ **1.03×**（估平或超）；KeyGen768 / KeyGen65 / Verify ≈ **0.84–0.88×**（仍略低于 H100）。  
- 整机估算相对吞吐的「优势」**完全依赖** Ascend 侧八卡线性扩展假设。  
- **测量条件**：分母 = Product **H100** 公开数；「整卡算力吃满」**不成立（来源未写）**；Product batch **未写**（Conf. 旁证 KEM 10⁶ / DSA 10⁵）。

---

## 6. 修订记录

| 日期 | 变更 |
|------|------|
| 2026-11-02 | 初版：HiDevLab 窄扫三算子 + Ascend ×8 估算 + NVIDIA Blog/Product 引用 |
| 2026-11-02 | 口径修正：H100 = **1× GPU**；列名 950PR×1 / ×8估 / cuPQC@1×H100 |
| 2026-11-02 | 测量条件核实：§2.3；Conf. PDF；撤回「整卡吃满」；条件比率 |
| 2026-11-02 | 与 PERF 对齐：suite-all `20261102-101604` 默认大 batch |
| 2026-11-02 | 删去反复「不是 8×H100」类措辞；主表曾短暂只留 Blog |
| 2026-11-02 | §2.2 补 Blog/Product 出处与新旧 |
| 2026-11-02 | **主分母改 Product 官方页**（用户：官网数据更权威）；Blog 退备查；重算 Comp A/B |
| 2026-11-02 | 主表由窄扫遗留的 3 行扩为 Product 已公布的 **6 算子**（KEM-768 KeyGen/Encaps/Decaps + DSA-65 KeyGen/Sign/Verify） |
| 2026-11-02 | 澄清：Product 文案虽写支持 512/768/1024·44/65/87，但 **ops/s 只给 768+65**；Blog **同样只给 768+65** |
| 2026-11-02 | 去掉 Comp A/B 代号：改用「单卡相对吞吐」「整机估算相对吞吐」等可直接读懂的列名 |
| 2026-11-03 | 新增 §3.2：batch 差两个数量级时的公平比法（饱和曲线 / 大 batch 探顶 / 自测 cuPQC@4096；禁止比例外推） |
| 2026-11-03 | 主表 cuPQC KeyGen768：`13.5×10⁶` 改为 `1.35×10⁷`（不强制与其它行统一 10⁶ 幂次） |
| 2026-11-06 | cuPQC 列名去掉「单卡」、只写 **H100**；Sign65 `0.6×10⁶` → **`6.0×10⁵`**；相对吞吐列改称「950×1 相对吞吐」 |
| 2026-11-06 | §2.2 / 表注补**推测**：Product 与 Blog 同档 → 大概率单块 H100（或近 SXM5），非整机多卡加总 |
