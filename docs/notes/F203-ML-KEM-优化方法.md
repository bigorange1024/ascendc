# FIPS 203 / ML-KEM — 优化方法（独立成篇）

| 项 | 内容 |
|----|------|
| **跟踪** | [`qa/TODO.md`](../../qa/TODO.md) · **T-f203-opt-docs** |
| **读者** | 懂格密码、不熟本仓的实现者 / 产品侧技术领导 |
| **目的** | 一篇讲清：端到端**计算流程**、相对朴素路径的**优化点**、**硬件组件**怎么用 |
| **范围** | **仅 F203 / ML-KEM**；F204 / F205 另篇（见 TODO） |
| **数字真源** | 910B3：[`qa/pqc_operators_perf_910B3.md`](../../qa/pqc_operators_perf_910B3.md) · [`qa/pqc_operators_perf_by_route.md`](../../qa/pqc_operators_perf_by_route.md) §1–2/§8；950 批处理：[`ascend950-tests/PERF-950PR-2026-11-02.md`](../../ascend950-tests/PERF-950PR-2026-11-02.md)（**不入** by-route） |
| **刷新** | 2026-11-04（在 2026-09「概况」上改写升级；对齐 v2.0） |
| **取代关系** | 概况短文 [`ML-KEM-优化技术与性能瓶颈概况.md`](ML-KEM-优化技术与性能瓶颈概况.md) **降为历史入口**；优化叙事以**本文**为准 |

**价值一句话（对外）**：在昇腾上沉淀面向产品的 ML-KEM（FIPS 203）优化实现能力——910 侧 Ops12 端到端 stable，950 侧批处理吞吐矩阵可对标业界 GPU 方案（口径见 COMPARE，**勿与 ΣTD 混比**）。

---

## 0. 本文怎么读

| 章节 | 内容 |
|------|------|
| §1 | 交付范围与双路线 |
| §2 | 六算子端到端计算流程 |
| §3 | 优化方法分层菜单 + 硬件组件映射 |
| §4 | 效果怎么读（口径铁律 + 外链表） |
| §5 | 明确不做 / 慎用 |
| §6 | 积木级 note 索引 |

**口径铁律（全文通用）**

| 标记 | 含义 | 用途 |
|------|------|------|
| **ΣTD** | lean msprof Task Duration；**1-launch** | 910 算子本体快慢主口径 |
| **`T_pipe`** | 多-launch / 掐 D2H 的 Host 窗 | Â 分片等；**不宜当默认生产主栏** |
| **950 `ops/s`** | Host API 窗 · batch 吞吐 | 仅 `ascend950-tests/`；**禁止填 910 by-route** |
| 禁止 | host `[wall_sec]` / 压力环 wall 冒充算力 | — |

---

## 1. 交付形态

| 维度 | 现行做法 |
|------|----------|
| 参数组 | ML-KEM-**512 / 768 / 1024**（真 \(k=2/3/4\)；**禁**零垫凑核） |
| 算子集 Ops12 | PKE KeyGen/Encrypt/Decrypt + KEM KeyGen/Encaps/Decaps |
| **cube-ntt** | MIX：`AIC` 上 Cube MMAD 做 Tag5T / 2s1e 系 NTT·INTT + AIV 向量段 |
| **aiv-ntt** | 纯 AIV（蝶形等）；Decrypt 往往更短，Encrypt/Encaps 往往更贵 |
| Launch | stable 目标多为 **少 Host launch（常 1）**；历史多 launch 树在 history/frozen |
| 哈希 | 设备侧 SHAKE/SHA3（共享库）；Host 仅 oracle / 定点种子 |
| 910 入口 | [`examples/stable/ml-kem/`](../../examples/stable/ml-kem/) |
| 950 批处理 | [`ascend950-tests/probe-f203-mlkem-batch-950/`](../../ascend950-tests/probe-f203-mlkem-batch-950/)（与 910 **隔离**） |

正确性门禁：CPU / `SIM_DIRECT=1` / NPU vs golden·liboqs、KEM roundtrip（见 `scripts/stable_kem_liboqs_roundtrip.sh` 等）。

---

## 2. 端到端计算流程（六算子）

下列为**逻辑阶段**（与 FIPS 203 算法步骤对齐的工程折叠）；细节以 stable 树与对应 note 为准。

### 2.1 PKE KeyGen（Alg.13）

1. **Prep**：种子扩展 → SampleNTT 生成 Â（可双 AIV 分片）→ CBD 采 \(s,e\)（可双 AIV + MTE）。  
2. **Compute**：\(s\) NTT → 与 Â 内积/ basemul → \(e\) 叠加 → 编码公钥；私钥打包。  
3. **KEM 尾**（若走 Alg.19）：设备内嵌 \(H(\mathrm{ek})\)、拼 `dk`（少二次 Host 往返）。

### 2.2 PKE Encrypt（Alg.14）

1. 解公钥 / 采噪声 / SampleNTT（按路线）。  
2. **NTT 域**：消息与噪声进入 NTT；与 Âᵀ、公钥点积（**UB 驻留**融合，中间态尽量不落 GM）。  
3. INTT → Compress / ByteEncode → 密文 \(c=c_1\|c_2\)。  
4. 生产路径目标：**1 Host launch** 内完成（历史 2-launch 仅考古）。

### 2.3 PKE Decrypt（Alg.15）

1. 解密文 → NTT 域乘私钥 → INTT → 解压缩得消息。  
2. **1-launch** 融合为主；剖面常见「scalar / CrossCore wait 占比高」——正确性同步成本与吞吐要分开读。

### 2.4 KEM KeyGen / Encaps / Decaps（Alg.19–21）

| 算子 | 相对 PKE 的增量 |
|------|-----------------|
| KEM KeyGen | ≈ PKE KeyGen + \(H(\mathrm{ek})\) / 拼 dk |
| Encaps | ≈ Encrypt + FO 尾（\(G\)/\(H\) 等） |
| Decaps | ≈ Decrypt + **重加密** + FO 选择（交付默认 **无 `-ct`** stable；CT 专题另树） |

**读图**：各参数组通常 **Decaps 最重**；cube 上 Encaps 常接近 Encrypt；aiv 上 Encrypt/Encaps 往往显著贵于 KeyGen。

---

## 3. 优化方法（分层菜单）

每条格式：**做了什么 → 解决什么 → 硬件/组件 → 深读**。

### 3.1 数据契约层（决定「能并行什么」）

| 优化 | 要点 | 硬件/组件 | 深读 |
|------|------|-----------|------|
| **Tag5T / 2s1e NTT** | Encode → int8 MMAD → RouteA + mod \(q\) | **AIC Cube MMAD** + AIV | [`MLKEM-NTT-实现总结.md`](MLKEM-NTT-实现总结.md) |
| **poly-batch 整 poly 驻留** | 禁 limb 面对半；活跃 NTT 段禁 Gather | 单 AIV UB 容量纪律 | [`MLKEM-NTT-向量与标量实现指南.md`](MLKEM-NTT-向量与标量实现指南.md) |
| **NTT 域内积 + lazy mod** | basemul 块内约简；行累加可延后 mod | AIV 向量乘加 | [`F203-2s1e-NTT内积UB融合技术总结.md`](F203-2s1e-NTT内积UB融合技术总结.md) |
| **真 \(k\) 几何** | 512/768/1024 真维；禁 pad-to-4/8 | 核数/batch 与参数一致 | `docs/specs/fips203-mlkem*-parameter-card.md` |

### 3.2 融合 / 流水线层（减 GM 与 launch）

| 优化 | 要点 | 硬件/组件 | 深读 |
|------|------|-----------|------|
| **NTT↔内积 UB 驻留** | 中间态不落 GM | **UB** 驻留；少 GM | 同上 · Encrypt 行18–19 note |
| **少 Host launch** | Decrypt/Encaps/Decaps 压到 1-launch 级 | Host ACL launch 次数 | history `round_003_pke_decrypt_1launch` |
| **KeyGen prep∥compute** | Â+CBD 与 NTT/编码切开；KEM 尾内嵌 | 双阶段仍可同图或少 launch | KeyGen / KEM notes |
| **MIX SoftSync / GATE** | CrossCore 握手纪律；正确性优先于乱砍 sync | AIC↔AIV **SyncAll/GATE** | [`MIX-Encrypt-Encaps-反卡死拓扑技术总结.md`](MIX-Encrypt-Encaps-反卡死拓扑技术总结.md) |

### 3.3 微内核 / 向量层

| 优化 | 要点 | 硬件/组件 | 深读 |
|------|------|-----------|------|
| **ByteEncode₁₂ + prefetch** | 向量 pack + 预取 | AIV + MTE | [`F203-ByteEncode12-prefetch技术总结.md`](F203-ByteEncode12-prefetch技术总结.md) |
| **CBD η=2：双 AIV + MTE2** | 相对 SWAR/LUT 探针路径 | **双 AIV**、MTE | [`F203-CBD-eta2-性能优化技术总结.md`](F203-CBD-eta2-性能优化技术总结.md) |
| **Compress/Decompress 统一整数舍入** | `2^37/q` 等；CT 友好 | AIV 向量 | Compress notes |
| **SampleNTT 672B XOF + rej** | 正确性优先；局部墙常在 SHAKE | SHAKE 次数 · AIV | [`F203-Alg7-SampleNTT-单poly技术总结.md`](F203-Alg7-SampleNTT-单poly技术总结.md) |
| **prep 双 AIV + SHAKE ProcessInline** | 修内嵌 `blockIdx` 误用；Â 分片 | 双 AIV · Inline | [`F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md`](F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md) |
| **Pipe 细同步** | 收窄 `PipeBarrier`，避免虚低 tick | Pipe 同步粒度 | prep Pipe note |

### 3.4 哈希层（共享库）

| 优化 | 要点 | 说明 |
|------|------|------|
| Keccak `PermuteFast` / R4 标量 OPT | 共享 `keccak_f1600` / SHAKE | **e2e ΣTD 可几乎不动**（哈希非主导段时）；勿把「内核绿了」读成吞吐大涨 |
| 设备 SHA3-256/512 向量后端 | **未**换生产（原 T21 **不再做**） | 下一阶若重启须单独立项 |

### 3.5 路线选型（同正确性、不同画像）

| 路线 | 更合适 | 更贵（典型 1024 画像） |
|------|--------|------------------------|
| **cube-ntt** | KeyGen / Encrypt / Encaps / Decaps 多数 | Decrypt 不如 aiv |
| **aiv-ntt** | **Decrypt** | Encrypt / Encaps / Decaps |

业务可按算子选路线，不必「全 cube」或「全 aiv」。

### 3.6 硬件组件一览（F203 常用）

| 组件 | 在 F203 中的角色 |
|------|------------------|
| **AIC / Cube MMAD** | cube-ntt 路线 NTT·INTT 主力 |
| **AIV**（含双 AIV） | 向量段、CBD/Sample、aiv-ntt 全路径、prep 分片 |
| **UB / L1** | 融合驻留、poly-batch；容量纪律决定能否融合 |
| **MTE** | CBD 等搬运与双缓冲 |
| **SyncAll / SoftSync / GATE** | MIX 跨核握手；性能与正确性耦合 |
| **`RegTensor`（AscendC Reg）** | 950 批处理 VF/SIMD 热路径寄存器张量（核内效率）；见 `ascend950-tests/` |
| **`MULTI_INST` / blockDim** | 满核：每 AIC/AIV **一份完整算子实例**（原 T23，已采）；禁单核时间×N 冒充 | [`ML-KEM-满卡多实例吞吐模型.md`](ML-KEM-满卡多实例吞吐模型.md) |

### 3.7 950 批处理（吞吐侧，口径独立）

| 点 | 说明 |
|----|------|
| 树 | `ascend950-tests/probe-f203-mlkem-batch-950/` |
| 优化叙事 | 大 batch Host API + 设备 VF（含 **RegTensor**）叠加热路径；与 910 Ops12 ΣTD **不可直接横比** |
| 证据 | 正确性矩阵、suite-all 性能、COMPARE vs cuPQC → PERF / COMPARE 文档 |
| 铁律 | **950 数禁止写入** by-route 910 表 |

---

## 4. 效果怎么读

### 4.1 910B3 · 单算子 ΣTD

- **权威数字**：[`pqc_operators_perf_910B3.md`](../../qa/pqc_operators_perf_910B3.md)（按算子/路线）；按路线入口 [`by-route`](../../qa/pqc_operators_perf_by_route.md) **§1 aiv-ntt · §2 cube-ntt**。  
- **量级印象**（历史摘录，**以表为准**）：1024 cube Decaps 约 **1 ms** 档；Decrypt aiv 明显短于 cube；Decaps 通常最重。  
- Cube KeyGen 满核 lean 等见 by-route / `_910B3` §4（勿与单实例 ΣTD 混读）。

### 4.2 满核多实例

契约与 \(\eta\)：[`ML-KEM-满卡多实例吞吐模型.md`](ML-KEM-满卡多实例吞吐模型.md)。  
**已完成**「每核一份实例」满核模型；**不再**追单核流水 / Host 多流（原 T-pipeline **关闭**）。

### 4.3 Â 分片（incubating）

by-route **§8**：`T_pipe` 已采 910B3；结论 **不宜默认开**。写优化文时仅作对照，**不作** Ops12 默认卖点。

### 4.4 积木级历史收益（说明「抠过什么」，勿与 §4.1 混比）

| 积木 | 量级印象（探针/纪要） |
|------|------------------------|
| ByteEncode prefetch | 全链路一例约 −9% tick |
| CBD P2 | 探针约 −46% vs 前代 |
| prep 双 AIV + Inline | 纪要约 −41%（相对分片故障前） |
| NTT+内积融合 / 少 launch | 从多 launch、多 GM 收到 Ops12 亚毫秒档 |

### 4.5 瓶颈（读优化优先级用）

| 层 | 现象 |
|----|------|
| 有剖面 | 融合核 **scalar / CrossCore wait** 占比可极高；SampleNTT 段 **SHAKE ≫ 解交织 ≫ rej** |
| 画像 | Decaps 端到端最重；aiv 的 Encrypt/Encaps 偏贵 |
| 测量 | ΣTD 不含完整 Host wall；系统 QPS 须另口径（950 batch 或显式多实例） |

---

## 5. 明确不做 / 慎用

| 项 | 状态 |
|----|------|
| NTT 内宽表 `Matmul<>` / 旧 Gather 主路径 | **废弃** · [`NTT-Matmul路线废弃说明.md`](NTT-Matmul路线废弃说明.md) |
| limbsplit / 零垫凑 \(k\) | **禁止** |
| Host 冒充设备 FO / 生产 SHA3 | **禁止** |
| KEM Â 分片作默认生产 | **不宜默认开** |
| 单核流水 / 多流 QPS 研究（T-pipeline） | **不再做**（已有 950 批处理） |
| 方法论 / skills 价值论证 | **不写进本文** |
| 把 950 数填进 910 by-route | **禁止** |
| 设备向量 SHA3 换后端（原 T21） | **不再做**（除非新立项） |

---

## 6. 附录：积木 note 索引

| 主题 | 文档 |
|------|------|
| NTT 契约 / 向量指南 | `MLKEM-NTT-实现总结.md` · `MLKEM-NTT-向量与标量实现指南.md` |
| UB 融合 / 内积 | `F203-2s1e-NTT内积UB融合技术总结.md` · Encrypt 行18–19 |
| CBD / Encode / Compress / SampleNTT | `F203-CBD-*` · `F203-ByteEncode*` · Compress\* · `F203-Alg7-*` |
| KeyGen prep | `F203-KeyGen-prep*` · KEM Alg.19–21 全链总结 |
| 满核模型 | `ML-KEM-满卡多实例吞吐模型.md` |
| 旧概况（历史） | [`ML-KEM-优化技术与性能瓶颈概况.md`](ML-KEM-优化技术与性能瓶颈概况.md) |
| 950 | [`ascend950-tests/INDEX.md`](../../ascend950-tests/INDEX.md) · PERF · COMPARE |
| 打开项 | [`qa/TODO.md`](../../qa/TODO.md)（本文 = **T-f203-opt-docs** 正文） |

---

**维护**：数字变更先改 `qa/pqc_operators_perf_*.md` / 950 PERF，再改 §4 表述；积木原理变更回链 §3 表格，避免本文膨胀成第二本「探针日记」。
