# Ascend 950PR vs cuPQC@H100 — 批处理吞吐对照（2026-11-02）

> **范围**：Host API 批处理吞吐（ops/s）。**不是** 910B3 `ΣTD` / `T_pipe`；**禁止**写入 [`qa/pqc_operators_perf_by_route.md`](../qa/pqc_operators_perf_by_route.md)。  
> **950PR 实测**：HiDevLab `100.107.12.124` · **×1 NPU** Ascend950PR · CANN 9.1 · **权威源 = suite-all stamp `20261102-101604`**（144/144；与 [`PERF-950PR-2026-11-02.md`](PERF-950PR-2026-11-02.md) **同一 CSV**）。窄扫 `20261102-090700` 仅作历史冒烟，**不再**作主表数字。  
> **950PR 整机估算**：一台完整 950PR **服务器 = 8× NPU**；仅对 **Ascend 侧**做「单卡实测 ×8」线性外推（见 §假设）。  
> **cuPQC@H100**：分母 = 公开源给出的 **1× H100** vendor-reported batched 吞吐（见 **§2.3 测量条件**）。**禁止**对 H100 再 ×8。先前「整卡算力吃满 / full GPU」属**本仓推断**，**一级来源未写明** SM 满载 / streams —— 已撤回该表述。  
> **对照主栏**：仍为 Encaps768 / Sign65 / Verify65 三行；读数 = suite-all **默认大 batch**（KEM **B=3584** · DSA Sign/Verify **B=4096**），与 PERF 峰值表中「对齐默认 B=…」旁注一致。

---

## 0. 对照口径（先读）

| 列 / 对照 | 含义 | 可否 ×N |
|-----------|------|---------|
| **950PR×1 NPU** | 本仓 HiDevLab **单卡**实测 | 实测值，不外推 |
| **950PR×8 NPU estimate** | 一台 950PR **整机**（8 NPU 各跑同批处理）的线性估算 = ×1 ×8 | **仅 Ascend 侧**允许此估算；整机未测 |
| **cuPQC on 1× H100** | NVIDIA 公开页在 **单块 H100** 上报告的 batched 吞吐（条件见 §2.3） | **禁止 ×8 H100**；不是 8-GPU 节点 |

**两档对照（比率分母始终是同一块 H100，且受 §2.3 条件约束）：**

- **Comparison A**：`950PR×1 NPU` ÷ `1× H100`（卡对卡；**条件比率**）。  
- **Comparison B**：`950PR×8 NPU estimate` ÷ **同一** `1× H100`（一机 8 NPU 估 vs **一块** H100；**不是** 8×H100；**条件比率**）。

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

### 2.2 cuPQC 公开数字一览（须有引用；禁止臆造；禁止再 ×8）

| 标签 | 来源 | 硬件原文 | ML-KEM-768（KeyGen / Encaps / Decaps） | ML-DSA-65（KeyGen / Sign / Verify） |
|------|------|----------|----------------------------------------|--------------------------------------|
| **A · Blog** | [Introducing NVIDIA cuPQC…](https://developer.nvidia.com/blog/introducing-nvidia-cupqc-for-gpu-accelerated-post-quantum-cryptography/)（2024-12-03） | ML-KEM：***a single* NVIDIA **H100 SXM5** GPU**；ML-DSA：*an NVIDIA **H100** GPU*（同文未再写 SXM5） | 13.3M / **9.3M** / 8.0M /s | 6.5M / **1.0M** / **5.7M** /s |
| **B · Product** | [cuPQC \| NVIDIA Developer](https://developer.nvidia.com/cupqc) | ***On NVIDIA H100 GPU***（未写 SXM5 / 未写 batch） | 13.5M / **9.0M** / 8.5M /s | 6.5M / **0.6M\*** / **5.0M** /s |
| **C · Conf. PDF** | [Accelerating PQC on GPUs](https://na.eventscloud.com/file_uploads/933c1330805e495bea66a4e4b9e1d559_Day2-1620-NVIDIAAcceleratingPQCwithGPUs.pdf)（Yarkin Doroz · Real World PQC Conf.） | 表头 **NVIDIA H100 SXM5**；脚注 batch | 13.88 / **9.69** / 8.25 Mops/s（B=**1 000 000**） | 6.38 / **0.60** / **4.95** Mops/s（B=**100 000**） |

\*产品页原文写为 `0.6 sign/s`；同句另有 `6.5M keygen/s`、`5.0M verify/s` 及相对单核 EPYC「65×」加速，故按 **0.6M sign/s** 解读（与 Source C 的 0.60 一致）。若严格字面 `0.6` ops/s 则与同页叙事矛盾，**不采用**。

**本对照主栏**：Encaps / Sign / Verify 用 **Source A（Blog）**；Source B/C 作旁注。第三方 tech note **未**含 cuPQC 数字。  
**数值单位**：下表 H100 列 = **per-GPU**（与「single / On H100」原文一致）；**不要**再 ×8。

### 2.3 H100 / cuPQC 测量条件（核实；只写来源有的）

要核实的是：**这些吞吐是在什么算力条件下测的**（卡数、形态、batch、吞吐定义、是否多卡合计、是否声明满 SM），**不是**去猜「是不是单卡满算力」。

#### 已核实（有原文）

| 条件项 | 结论 | 依据 |
|--------|------|------|
| **GPU 数量** | **1× H100**（非多卡合计） | Blog：*Using a **single** NVIDIA H100 SXM5 GPU*（ML-KEM 段）；全文无 multi-GPU / DGX / 8× 表述。Product：*On NVIDIA H100 GPU*（单数）。Conf. PDF 表头同为 H100 SXM5，脚注只写 batch，无多卡。 |
| **形态 SXM vs PCIe** | Blog ML-KEM / Conf. PDF：**H100 SXM5**。Product 与 Blog ML-DSA 句：**只写 H100**，**未**写 SXM 或 PCIe。 | 同上三源。**不能**把 Product 数字自动标成 SXM5，除非另有出处。 |
| **参数组** | ML-KEM-**768**；ML-DSA-**65**（本表用到的 Encaps / Sign / Verify） | Blog、Product、Conf. PDF 均点名。 |
| **吞吐定义** | **operations per second**（keygen / encaps / decaps / sign / verify） | Blog：*million key generations / encapsulations / … per second*；Product：`keygen/s`、`encap/s`、…；Conf. PDF：*Operations/sec (in Millions)* + *Amortized GPU Time*。 |
| **per-GPU vs 多卡合计** | **per-GPU**（单卡报告值） | 「single / On H100」+ 无 aggregate / node 措辞。 |
| **是否 batched** | **是**（batched / high-throughput batch） | 三源均写 batched。 |
| **Batch 大小** | Blog / Product：**未写**。Conf. PDF：**ML-KEM B = 1 000 000**；**ML-DSA B = 100 000**（脚注 *cuPQC runs on batches of …*）。 | Conf. PDF 是目前找到的**唯一**写明 H100 上 batch 的 NVIDIA 一级材料；数值更接近 Product（Sign 0.60 / Verify ~5.0），与 Blog Sign **1.0M** / Verify **5.7M** 有差。 |
| **CPU 对照基线**（仅理解加速比，非本表分母） | Blog：Intel Raptor Lake **i7-13700K**；Product / Conf. PDF：单核 **AMD EPYC 7313P**（liboqs） | 说明 A 与 B/C **不是同一对照实验**，加速比不可混读。 |

#### 未声明 / 未知（来源未写 → 禁止当成事实）

| 条件项 | 状态 |
|--------|------|
| **Full SM utilization / 「整卡算力吃满」** | **未声明**。Blog/Product/Conf. PDF **均无** “full GPU”、“100% SM”、“peak occupancy” 等措辞。先前本仓写「整卡吃满」= **推断，已撤回**。 |
| **Concurrent CUDA streams** | **未声明**。 |
| **PCIe H100 是否也能跑出同数** | **未知**（仅 SXM5 或笼统 “H100”）。 |
| **计时是否含 H2D/D2H / Host API** | **未对齐说明**。Conf. PDF 用 *Amortized GPU Time*；Blog 强调可避免 host↔device 传消息 → 与本仓 Host API 边界**可能不同**。 |
| **warmups / iterations / 时钟 / 功耗墙** | **未公布**。 |
| **DSA 消息长度** | **未公布**（本仓默认 64B）。 |
| **Blog 9.3M Encaps 对应的精确 batch** | **未知**（Blog 未写；不能把 Conf. PDF 的 10⁶ **直接**安到 Blog 行上，只能作旁证）。 |
| **库版本 / cuPQC SDK 版本** | Blog（2024-12）与 Product/Conf.（后续，Product 加速比贴近 Conf.）**可能不同**；Sign/Verify 数值差即一例。 |

#### 对先前「1×H100」表述的裁定

| 表述 | 是否站得住 |
|------|------------|
| 分母是 **1× H100**（不是 8×H100 节点） | **支持**（Blog *single*；Product 单数 *On … H100*）。 |
| Blog 主数字测在 **H100 SXM5** | **支持**（ML-KEM 段原文）；ML-DSA 段只写 H100，**弱一点**但仍同文。 |
| 「**整卡算力吃满** / full-chip」 | **不支持**（来源未写）→ 已从标题口径与 caveats 删除。 |
| 「与 950 默认 B=3584/4096 同 batch」 | **不支持**；Conf. PDF 反而给出 **大得多** 的 batch（10⁶ / 10⁵）。 |

---

## 3. 主对照表（默认大 batch）

单位：**ops/s**。比率 = `950 列 / cuPQC@1×H100`（>1 表示 950 侧更快）。  
分母始终是 **同一块 H100**（Source A 或 B），**不是** 8×H100。  
**比率均为条件比率**：仅在 §2.3 已核实的 H100 条件（及脚注所列未知项）下解读；**不是**同 harness / 同 batch / 同计时边界的严格对拍。

| 算子 | 950PR×1 NPU（实测） | batch | 950PR×8 NPU estimate (=×8) | cuPQC **1× H100** A (Blog)† | cuPQC **1× H100** B (Product)‡ | Comp A：×1/A | Comp B：×8估/A | ×1/B | ×8估/B |
|------|--------------------:|------:|---------------------------:|---------------------------:|------------------------------:|-------------:|---------------:|-----:|-------:|
| ML-KEM Encaps **768** | **1.612×10⁶** | 3584 | **1.289×10⁷** | 9.3×10⁶ | 9.0×10⁶ | **0.17×**§ | **1.39×**§ | 0.18×§ | 1.43×§ |
| ML-DSA Sign **65** | **1.708×10⁵** | 4096 | **1.366×10⁶** | 1.0×10⁶ | 0.6×10⁶\* | **0.17×**§ | **1.37×**§ | 0.28×§ | 2.28×§ |
| ML-DSA Verify **65** | **5.393×10⁵** | 4096 | **4.315×10⁶** | 5.7×10⁶ | 5.0×10⁶ | **0.095×**§ | **0.76×**§ | 0.11×§ | 0.86×§ |

脚注：

- † **Source A**：*single* H100 **SXM5** · batched · ML-KEM-768 / ML-DSA-65 · ops/s；**batch 未写**；**未写** full-SM / streams。  
- ‡ **Source B**：*On NVIDIA H100 GPU* · 未写 SXM/PCIe、未写 batch；数值更近 Source C（Conf. PDF：KEM B=10⁶、DSA B=10⁵）。  
- § **条件比率**：950 为 Host API @ B=3584/4096（suite-all `20261102-101604`）；H100 为 vendor batched（Blog 未知 B，或 Conf./Product 旁证 B≃10⁶/10⁵）。勿读成「同条件下卡对卡胜负」。  
- **与 PERF 对齐**：上表 ×1 列 = PERF 峰值表中「对齐默认 B=…」那一档（Encaps768 默认 B 即峰值；Sign65 / Verify65 峰值分别在 B=1792）。  
- Sign65：表内 **B=4096 = 1.708×10⁵**；扫点峰值 **1.715×10⁵** @ B=**1792**。  
- Verify65：表内 **B=4096 = 5.393×10⁵**；扫点峰值 **5.832×10⁵** @ B=**1792**（若用峰值则 Comp B / A ≈ **0.82×**）。  
- 窄扫 `090700` 同点：1.605×10⁶ / 1.710×10⁵ / 5.374×10⁵（与上表偏差 **&lt;1%**，不再并列主栏）。  
- 第三方 CSV @同 batch：Encaps768 1.609×10⁶ · Sign65 1.701×10⁵ · Verify65 5.412×10⁵（与 HiDevLab 同量级）。

### 3.1 反向读数（1× H100 ÷ 950，便于口头汇报；同为条件比率）

| 算子 | 1×H100(A) ÷ ×1 NPU | 1×H100(A) ÷ ×8估 | 1×H100(B) ÷ ×1 NPU | 1×H100(B) ÷ ×8估 |
|------|-------------------:|-----------------:|-------------------:|-----------------:|
| Encaps768 | **5.8×**§ | 0.72×§（950 估更快） | 5.6×§ | 0.70×§ |
| Sign65 | **5.9×**§ | 0.73×§ | 3.5×§ | 0.44×§ |
| Verify65 @4096 | **10.6×**§ | **1.32×**§（H100 仍快） | 9.3×§ | 1.16×§ |

---

## 4. 假设与 Caveats（必读）

1. **仅 Ascend 侧做 ×8**：`950PR×8 NPU estimate = 单卡实测 ×8`，对应「一台 950PR 服务器 8 张 NPU、各跑独立批处理」的**线性外推**。假设无 PCIe/host 排队、无跨卡同步、无多进程抢同一 Host/网卡。完整 8 NPU 机**未测**；真实整机可能显著低于 ×8。  
2. **测试环境是 ×1 NPU**；「×8」列全部标 **estimate**。  
3. **H100 分母 = 1× GPU（已核实）**；**不是**「整卡吃满已证实」。公开源支持 *single H100 (SXM5)* + batched ops/s；**不支持**把「满 SM / full chip」写成事实。**禁止**对 H100 列做 ×8，**禁止**暗示 NVIDIA 侧与 950PR「同样 8 卡对齐」。  
4. **两档对照**：Comp A = 1 NPU vs **1 H100**；Comp B = 8 NPU 服务器估 vs **同一块 1 H100**（不是 vs 8×H100）。比率标 **§条件**。  
5. **参数对齐**：仅 Encaps**768** / Sign**65** / Verify**65**。KeyGen/Decaps 及其它参数组见 suite-all / PERF，**不**与未引用的 cuPQC 数字硬比。  
6. **API / batch / 消息长度**：950 为 Host API + DSA 默认 64B message；cuPQC Blog **未给** batch，Conf. PDF 给 **B=10⁶（KEM）/ 10⁵（DSA）** —— 与 950 的 3584/4096 **差两个数量级**。故比率是 **粗粒度量级对照**，不是严格同 harness 对拍。  
7. **Source A vs B/C**：Sign / Verify / Encaps 略有出入（基线 CPU 与可能的库版本不同）；汇报时写清引用哪一源。Product 的 Sign/Verify 与 Conf. PDF 更一致。  
8. **Tech note 无 cuPQC 表**：不能把第三方 PDF 当成已有竞品对照；本文件为仓库内正式对照入口。  
9. **suite-all 权威**：主表三算子已切到 stamp `20261102-101604` 默认大 batch（与 PERF 同源）；窄扫仅作 &lt;1% 交叉印证。扩 18 算子对照表可另开附录。

---

## 5. 一句话结论（相对 Source A · Blog · 分母恒为 1× H100 · 条件比率）

- **Comp A（×1 NPU vs 1× H100）**：Encaps768 / Sign65 约 **0.17×**（H100 约 **5.8–5.9×**）；Verify65@4096 约 **0.095×**（H100 约 **11×**）。  
- **Comp B（×8 NPU 估 vs 同一 1× H100）**：Encaps / Sign 约 **1.4×**（估超 H100）；Verify 约 **0.76×**（仍略低于 H100）。  
- Comp B 的「整机优势」**完全依赖** Ascend 侧线性扩展假设；NVIDIA 侧**没有**对应的 8×H100 假设。  
- **测量条件裁定**：先前「1× H100」**成立**；先前「整卡算力吃满」**不成立（来源未写）**；H100 侧 batch 仅 Conf. PDF 写明（KEM 10⁶ / DSA 10⁵），Blog 主数字的 batch **仍未知**。

---

## 6. 修订记录

| 日期 | 变更 |
|------|------|
| 2026-11-02 | 初版：HiDevLab 窄扫三算子 + Ascend ×8 估算 + NVIDIA Blog/Product 引用 |
| 2026-11-02 | **口径修正**：明确 H100 = **1× GPU**（禁止 ×8 / 禁止「也是 8 卡」）；列名改为 950PR×1 / ×8估 / cuPQC@1×H100；Comp A/B 分母均为同一块 H100。数值未改。 |
| 2026-11-02 | **测量条件核实**：新增 §2.3；引入 Conf. PDF（KEM B=10⁶、DSA B=10⁵）；**撤回**「整卡算力吃满 / full GPU」；比率标为条件比率；注明 Blog batch / SM / streams / 计时边界仍未知。 |
| 2026-11-02 | **与 PERF 对齐**：主表 950 列改用 suite-all `20261102-101604` 默认大 batch（Encaps768 **1.612×10⁶** · Sign65 **1.708×10⁵** · Verify65 **5.393×10⁵**）；窄扫数字退为脚注；比率两位有效数字基本不变。 |
