# Ascend 950PR vs cuPQC@H100 — 批处理吞吐对照（2026-11-02）

> **范围**：Host API 批处理吞吐（ops/s）。**不是** 910B3 `ΣTD` / `T_pipe`；**禁止**写入 [`qa/pqc_operators_perf_by_route.md`](../qa/pqc_operators_perf_by_route.md)。  
> **950PR 实测**：HiDevLab `100.107.12.124` · **×1 NPU** Ascend950PR · CANN 9.1 · stamp `20261102-090700`（窄扫 encaps768 / sign65 / verify65）。  
> **950PR 整机估算**：一台完整 950PR **服务器 = 8× NPU**；仅对 **Ascend 侧**做「单卡实测 ×8」线性外推（见 §假设）。  
> **cuPQC@H100**：NVIDIA 公开数 = **1× H100** 上 **整卡算力吃满** 的 batched 吞吐（Blog：*single* H100 SXM5）。**禁止**对 H100 再 ×8，也**禁止**把 H100 说成「和 950PR 一样 8 卡」。  
> **suite-all**：本文件定稿时 **尚未** 拉回 18 算子全表；若后续 artifacts/runs 有 suite-all，应扩附录并刷新本主表。

---

## 0. 对照口径（先读）

| 列 / 对照 | 含义 | 可否 ×N |
|-----------|------|---------|
| **950PR×1 NPU** | 本仓 HiDevLab **单卡**实测 | 实测值，不外推 |
| **950PR×8 NPU estimate** | 一台 950PR **整机**（8 NPU 各跑同批处理）的线性估算 = ×1 ×8 | **仅 Ascend 侧**允许此估算；整机未测 |
| **cuPQC on 1× H100（full GPU）** | NVIDIA Blog/Product 公布的 **单块 H100** 吞吐；表述为整卡 / full-chip batched throughput | **禁止 ×8 H100**；不是 8-GPU 节点 |

**两档对照（比率分母始终是同一块 H100）：**

- **Comparison A**：`950PR×1 NPU` ÷ `1× H100`（卡对卡）。  
- **Comparison B**：`950PR×8 NPU estimate` ÷ **同一** `1× H100`（一机 8 NPU 估 vs **一块** H100 整卡；**不是** 8×H100）。

---

## 1. 指标定义

| 项 | 950PR（本仓实测） | cuPQC@**1× H100**（公开引用） |
|----|-------------------|-------------------------------|
| **KPI** | `ops/s = batch / (mean_host_api_us × 10⁻⁶)` | NVIDIA 公布的 batched **full-GPU** throughput（ops/s） |
| **计时边界** | 完整 Host API：打包、H2D、设备计算、同步、D2H、擦除；输入准备与 golden 比较在计时外 | 公开页未给出与本仓逐项对齐的 API 边界；标为 **vendor-reported batched throughput** |
| **warmups / iters** | `warmups=3` · `iterations=10`（`run-perf-950pr.sh`） | 未公布 |
| **对照参数** | ML-KEM-**768** Encaps · ML-DSA-**65** Sign / Verify | 同参数组（NVIDIA 营销/博客主表） |
| **默认大 batch** | KEM Encaps **B=3584**；DSA Sign/Verify **B=4096**（与第三方 tech note / `results.csv` 一致） | 未公布具体 batch；表述为 batched / high-throughput |
| **硬件粒度** | ×1 NPU 实测；×8 仅为服务器估算 | **始终 1× H100**（整卡算力；非节点总和） |

**950PR 选用读数规则**：优先 **文档默认大 batch** 上的 ops/s（近峰值）。Verify65 绝对值峰值在 B=1792（见脚注），对照表仍用 **B=4096** 与 Sign / tech note 对齐。

---

## 2. 数据来源

### 2.1 950PR×1 NPU 实测（权威列）

| 来源 | 路径 / 说明 |
|------|-------------|
| HiDevLab 窄扫 | `/opt/cursor/artifacts/hidevlab-950pr-perf-20261102-090700/`（`perf-suite-all.csv`） |
| 耐久摘要 | [`PERF-950PR-2026-11-02.md`](PERF-950PR-2026-11-02.md) |
| 第三方同口径 CSV | `thirdparty/ascend950-pqc-batch/Ascend-PQC/{ML-KEM/encaps,ML-DSA/sign,ML-DSA/verify}/results.csv`（与 tech note §12 一致；**非**本次 HiDevLab 扫点，作交叉印证） |
| Tech note | `/opt/cursor/artifacts/ascend950-pqc-docs/tech-note.txt` §12（**无** cuPQC 对照表 → 本文件新建） |

### 2.2 cuPQC on 1× H100（须有引用；禁止臆造；禁止再 ×8）

| 标签 | 来源 | 硬件表述 | ML-KEM-768（KeyGen / Encaps / Decaps） | ML-DSA-65（KeyGen / Sign / Verify） |
|------|------|----------|----------------------------------------|--------------------------------------|
| **A · Blog** | [Introducing NVIDIA cuPQC…](https://developer.nvidia.com/blog/introducing-nvidia-cupqc-for-gpu-accelerated-post-quantum-cryptography/)（NVIDIA Technical Blog） | **single** NVIDIA **H100 SXM5** GPU · batched（**整卡**吞吐，非 8-GPU 节点） | 13.3M / **9.3M** / 8.0M ops/s | 6.5M / **1.0M** / **5.7M** ops/s |
| **B · Product** | [cuPQC \| NVIDIA Developer](https://developer.nvidia.com/cupqc)（cuPQC-PK 产品页） | **NVIDIA H100 GPU**（未写 SXM5 / 未写 batch；仍按 **1× GPU** 解读） | 13.5M / **9.0M** / 8.5M ops/s | 6.5M / **0.6M\*** / **5.0M** ops/s |

\*产品页原文写为 `0.6 sign/s`；同句另有 `6.5M keygen/s`、`5.0M verify/s` 及相对单核 EPYC「65×」加速，故本表按 **0.6M sign/s** 解读并在 caveats 标明原文单位疑似漏写 `M`。若严格字面 `0.6` ops/s 则与同页叙事矛盾，**不采用**。

**本对照主栏**：Encaps / Sign / Verify 用 **Source A（Blog）**；Source B 作旁注列。第三方 tech note **未**含 cuPQC 数字。  
**数值单位**：下表 H100 列保持 **per-GPU**（与引用原文一致）；**不要**把这些数当成 8 卡节点再乘 8。

---

## 3. 主对照表（默认大 batch）

单位：**ops/s**。比率 = `950 列 / cuPQC@1×H100`（>1 表示 950 侧更快）。  
分母始终是 **同一块 H100**（Source A 或 B），**不是** 8×H100。

| 算子 | 950PR×1 NPU（实测） | batch | 950PR×8 NPU estimate (=×8) | cuPQC **1× H100** A (Blog) | cuPQC **1× H100** B (Product) | Comp A：×1/A | Comp B：×8估/A | ×1/B | ×8估/B |
|------|--------------------:|------:|---------------------------:|---------------------------:|------------------------------:|-------------:|---------------:|-----:|-------:|
| ML-KEM Encaps **768** | **1.605×10⁶** | 3584 | **1.284×10⁷** | 9.3×10⁶ | 9.0×10⁶ | **0.17×** | **1.38×** | 0.18× | 1.43× |
| ML-DSA Sign **65** | **1.710×10⁵** | 4096 | **1.368×10⁶** | 1.0×10⁶ | 0.6×10⁶\* | **0.17×** | **1.37×** | 0.29× | 2.28× |
| ML-DSA Verify **65** | **5.374×10⁵** | 4096 | **4.299×10⁶** | 5.7×10⁶ | 5.0×10⁶ | **0.094×** | **0.75×** | 0.11× | 0.86× |

脚注：

- Encaps / Sign ×1 读数与 PERF 峰值一致（默认大 batch 即峰值）。  
- Verify65：**默认 B=4096** = 5.374×10⁵ ops/s（表内）；扫点绝对值峰值 **5.811×10⁵** @ B=**1792**（若用峰值则 Comp B / A ≈ **0.82×**）。  
- 第三方 CSV @同 batch：Encaps768 1.609×10⁶ · Sign65 1.701×10⁵ · Verify65 5.412×10⁵（与 HiDevLab 同量级）。

### 3.1 反向读数（1× H100 ÷ 950，便于口头汇报）

| 算子 | 1×H100(A) ÷ ×1 NPU | 1×H100(A) ÷ ×8估 | 1×H100(B) ÷ ×1 NPU | 1×H100(B) ÷ ×8估 |
|------|-------------------:|-----------------:|-------------------:|-----------------:|
| Encaps768 | **5.8×** | 0.72×（950 估更快） | 5.6× | 0.70× |
| Sign65 | **5.8×** | 0.73× | 3.5× | 0.44× |
| Verify65 @4096 | **10.6×** | **1.33×**（H100 仍快） | 9.3× | 1.16× |

---

## 4. 假设与 Caveats（必读）

1. **仅 Ascend 侧做 ×8**：`950PR×8 NPU estimate = 单卡实测 ×8`，对应「一台 950PR 服务器 8 张 NPU、各跑独立批处理」的**线性外推**。假设无 PCIe/host 排队、无跨卡同步、无多进程抢同一 Host/网卡。完整 8 NPU 机**未测**；真实整机可能显著低于 ×8。  
2. **测试环境是 ×1 NPU**；「×8」列全部标 **estimate**。  
3. **H100 始终是 1× GPU、整卡算力**：Blog 写 *single* H100 SXM5；Product 写 *On NVIDIA H100 GPU*。公开数已是 **full-GPU / 整卡吃满** 的 batched 吞吐，**不是**「8 卡机里抽一张」也**不是**「再 ×8 才算整机」。**禁止**对 H100 列做 ×8，**禁止**暗示 NVIDIA 侧与 950PR「同样 8 卡对齐」。  
4. **两档对照**：Comp A = 1 NPU vs **1 H100**；Comp B = 8 NPU 服务器估 vs **同一块 1 H100**（不是 vs 8×H100）。  
5. **参数对齐**：仅 Encaps**768** / Sign**65** / Verify**65**。KeyGen/Decaps 及其它参数组待 suite-all 或引用第三方 CSV 另表，**不**与未引用的 cuPQC 数字比对。  
6. **API / batch / 消息长度**：950 为 Host API + DSA 默认 64B message；cuPQC 公开页未给出同等边界与 batch，故比率是 **粗粒度量级对照**，不是严格同 harness 对拍。  
7. **Source A vs B**：Sign / Verify / Encaps 略有出入（库版本或基准配置可能不同）；汇报时写清引用哪一源。  
8. **Tech note 无 cuPQC 表**：不能把第三方 PDF 当成已有竞品对照；本文件为仓库内正式对照入口。  
9. **suite-all**：定稿时无更新的 18 算子 HiDevLab 全表；远端若另有 agent 在跑，**不打断**；拉回后应追加附录峰值并刷新比率。

---

## 5. 一句话结论（相对 Source A · Blog · 分母恒为 1× H100）

- **Comp A（×1 NPU vs 1× H100）**：Encaps768 / Sign65 约 **0.17×**（H100 约 **5.8×**）；Verify65@4096 约 **0.09×**（H100 约 **11×**）。  
- **Comp B（×8 NPU 估 vs 同一 1× H100）**：Encaps / Sign 约 **1.4×**（估超 H100）；Verify 约 **0.75×**（仍略低于 H100）。  
- Comp B 的「整机优势」**完全依赖** Ascend 侧线性扩展假设；NVIDIA 侧**没有**对应的 8×H100 假设。

---

## 6. 修订记录

| 日期 | 变更 |
|------|------|
| 2026-11-02 | 初版：HiDevLab 窄扫三算子 + Ascend ×8 估算 + NVIDIA Blog/Product 引用 |
| 2026-11-02 | **口径修正**：明确 H100 = **1× GPU 整卡**（禁止 ×8 / 禁止「也是 8 卡」）；列名改为 950PR×1 / ×8估 / cuPQC@1×H100；Comp A/B 分母均为同一块 H100。数值未改。 |
