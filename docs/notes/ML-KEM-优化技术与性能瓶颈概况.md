# ML-KEM 工程实现：优化技术 · 性能效果 · 当前瓶颈

> **2026-11-04**：优化叙事请改读 **[`F203-ML-KEM-优化方法.md`](F203-ML-KEM-优化方法.md)**（T-f203-opt-docs）。本文保留为 2026-09 概况快照，数字与打开项表述可能过期。

| 项 | 内容 |
|----|------|
| **性质** | 概况短文（给人读）；**不是**交付验收依据；**已被优化方法总文取代对外叙事** |
| **范围** | 现行交付：`examples/stable/ml-kem/{1024,768,512}/` 的 **Ops12**（cube-ntt + aiv-ntt 双路线 × 六算子） |
| **性能权威表** | [`qa/pqc_operators_perf_910B3.md`](../../qa/pqc_operators_perf_910B3.md)（现行）；旧全量台账 [`docs/history/notes/qa-active-metrics-summary-2026-10.md`](../history/notes/qa-active-metrics-summary-2026-10.md) |
| **刷新** | 2026-09-23（对齐 2026-09-21 SHA3 R4 全量 NPU 重测） |
| **口径硬规矩** | **算子性能主口径 = ΣTD**（lean msprof `Task Duration`；1-launch AIV/Cube）；**T_io 保留**（Host launch/sync/D2H 窗，不作算力主栏）；op/s ≈ `1e6/ΣTD_µs`；**禁止**用 host `[wall_sec]` / 压力环 wall 冒充；专条见 `qa/pqc_operators_perf_910B3.md` |


---

## 0. 一句话画像

本仓 ML-KEM 已在 Ascend 910B 上做成 **参数组 512/768/1024 × 双 NTT 路线 × PKE/KEM 六算子** 的 stable Ops12；正确性门禁（CPU / SIM / NPU vs liboqs、KEM roundtrip）已绿。  
性能上：**单算子设备端约亚毫秒～1+ ms**（1024 cube Decaps ≈ **1.09 ms**）；近期 SHA3 R4 标量优化对端到端 Σus **基本持平**（中位 Δ% ≈ +0.22%）。  
当前瓶颈 **不是**「Cube 算力不够打满」，而更接近：**哈希/采样与标量路径仍重、融合核里 scalar/跨核握手等待占比高、单核内并行已挖但多 AI Core 吞吐与向量 SHA3 尚未成为生产主线**。

---

## 1. 交付形态（读性能前先对齐）

| 维度 | 现行做法 |
|------|----------|
| 参数组 | ML-KEM-**1024 / 768 / 512**（真 \(k=4/3/2\)；禁零垫凑核） |
| 算子集 Ops12 | Alg.13–15 PKE + Alg.16–18 KEM；每参数组 × **cube-ntt** 与 **aiv-ntt** |
| cube-ntt | MIX：**Cube MMAD** 做 Tag5T / 2s1e 系 NTT·INTT + AIV 向量段 |
| aiv-ntt | **纯 AIV**（Gather 蝶形等）；Decrypt 往往更短、Encrypt/Encaps 往往更贵 |
| Launch | Ops12 图测/stable 目标多为 **少 Host launch（常 1）**；历史 2/3-launch 树已迁 history/frozen |
| 哈希 | 设备侧 **SHAKE / SHA3**（`library/shared/shake_xof_kernel`、`keccak_f1600_kernel`）；Host 仅 oracle / 定点种子 |
| 对照 | golden / liboqs 交叉；NPU 防挂死压力环与 Σus 分轨 |

路径入口：[`examples/stable/ml-kem/`](../../examples/stable/ml-kem/)。

---

## 2. 用了哪些优化技术（按层级）

下列均已在探针 / notes / stable 路径落地或合入共享库；细节见对应技术总结。

### 2.1 算法—数据契约层（决定「能并行什么」）

| 技术 | 要点 | 代表文档 |
|------|------|----------|
| **Tag5T / 2s1e NTT 三段式** | Encode → int8 MMAD（竖堆/平面 LUT）→ RouteA + mod \(q\)；与 FIPS/`ntt_study` 对齐 | [`MLKEM-NTT-实现总结.md`](MLKEM-NTT-实现总结.md) |
| **poly-batch 完整 poly 驻留单 AIV** | 禁止 limb 面对半；NTT S1–S3 **禁 Gather**（2s1e 活跃路径） | 同上 · [`MLKEM-NTT-向量与标量实现指南.md`](MLKEM-NTT-向量与标量实现指南.md) |
| **NTT 域内积 + lazy mod** | basemul 块内约简；行累加可 int64 后一次性 mod | [`F203-2s1e-NTT内积UB融合技术总结.md`](F203-2s1e-NTT内积UB融合技术总结.md) |
| **参数组真几何** | 768：Â[9]、polyvec6、INTT batch4；512：单 cube + polyvec4 等；禁 pad-to-4/8 | 参数卡 `docs/specs/fips203-mlkem{768,512}-parameter-card.md` |

### 2.2 流水线 / 融合层（减 GM 往返与 launch）

| 技术 | 要点 | 代表文档 |
|------|------|----------|
| **NTT↔内积 UB 驻留融合** | 中间态不落 GM；行 18 类乘加与 NTT 同驻留 | [`F203-2s1e-NTT内积UB融合技术总结.md`](F203-2s1e-NTT内积UB融合技术总结.md) · Encrypt 行18–19 note |
| **Decrypt / Encaps 少 launch 融合** | 生产 Decrypt **1 Host launch**；Decaps 压缩到更少 launch（图测战役 RB-D09/T30 → Ops12 1-launch） | [`docs/history/perf/round_003_…`](../history/perf/round_003_pke_decrypt_1launch/README.md) · qa 2026-09-10 |
| **KeyGen prep / compute 切分** | Â+CBD prep 与 NTT/内积/编码 compute；KEM 尾（H(ek)/拼 dk）内嵌 | KeyGen / KEM notes |
| **反卡死拓扑（MIX SoftSync / GATE）** | CrossCore 握手纪律；正确性优先于「再砍 sync」 | [`MIX-Encrypt-Encaps-反卡死拓扑技术总结.md`](MIX-Encrypt-Encaps-反卡死拓扑技术总结.md) 等 |

### 2.3 向量化与微内核层

| 技术 | 要点 | 效果量级（历史 SIM，非 Ops12 e2e） |
|------|------|-------------------------------------|
| **ByteEncode₁₂ 向量 + prefetch** | `BYTE_ENCODE12_VEC/SCATTER/PREFETCH=1` | encode-only ~25k→**17k**；全链路一例 ~86k→**78k** | [`F203-ByteEncode12-prefetch技术总结.md`](F203-ByteEncode12-prefetch技术总结.md) |
| **CBD η=2：SWAR/LUT → 双 AIV + MTE2** | P0–P2 | 探针一例 P1b **33k** → P2 **18k** tick | [`F203-CBD-eta2-性能优化技术总结.md`](F203-CBD-eta2-性能优化技术总结.md) |
| **Compress/Decompress 统一整数舍入** | `2^37/q` 等；CT 友好向量路径；对齐 liboqs 常数 | 向量探针 tick 约 3k 档 | Compress notes |
| **SampleNTT：672B XOF + 向量 rej** | 正确性优先；rej 实现档可切换 | 单 poly 全链 ~**80k**；瓶颈定性 SHAKE≫解交织≫rej | [`F203-Alg7-SampleNTT-单poly技术总结.md`](F203-Alg7-SampleNTT-单poly技术总结.md) |
| **KeyGen prep 双 AIV + SHAKE ProcessInline** | 修「内嵌子例程误用外层 blockIdx」；Â 8+8 分片 | 纪要称 prep 相关 tick 可降约 **~41%**（相对错误分片前） | [`F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md`](F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md) |
| **Pipe 细同步（Opt-5）** | 收窄 `PipeBarrier` 范围，避免虚低 tick | 与 CBD/prep 合入 | prep Pipe note |

### 2.4 哈希层（共享库，全 Ops12 受益）

| 技术 | 要点 | e2e 影响 |
|------|------|----------|
| **Keccak `PermuteFast`** | 相对 `PermuteChain` 的标量峰路径 | 合入 `keccak_f1600_kernel` / SHAKE |
| **`PackState8ToU64` 快路径** | 8B 对齐直接取 lane（R4） | SHAKE 挤出侧 |
| **满 rate 吸收 XOR 等 R4 标量 OPT** | `shake_general.h` 注释区 | **2026-09-21**：Ops12 36 档 NPU Σus 相对旧 hash **基本持平**（见 §3.3） |

> 解读：R4 改善的是**哈希内核标量路径**；在整算子里哈希若不是耗时主导段，e2e Σus 可以几乎不动——这与实测一致，**不能**把「R4 绿了」读成「吞吐已明显提升」。

### 2.5 路线分叉（同正确性、不同性能画像）

| 路线 | 擅长 | 偏贵处（1024 NPU 画像） |
|------|------|-------------------------|
| **cube-ntt** | KeyGen / Encrypt / Encaps / Decaps 多数更短 | Decrypt 仍亚毫秒但不如 aiv |
| **aiv-ntt** | **Decrypt** 明显更短（1024：320 µs vs cube 456 µs） | **Encrypt / Encaps** 约 1.2 ms 级，Decaps 更重 |

选择策略：交付保留双路线；业务侧可按算子选型（例如 Decrypt 偏 aiv，Encaps 偏 cube）。

### 2.6 明确不做 / 已废弃

| 项 | 状态 |
|----|------|
| NTT 内 `Matmul<>` 宽表 / Gather 路线 | **废弃**（见 [`NTT-Matmul路线废弃说明.md`](NTT-Matmul路线废弃说明.md)） |
| limbsplit / 零垫凑 \(k\) | **禁止** |
| Host 冒充设备 FO / 生产 SHA3 | **禁止** |
| 多 AI Core / 多 AIV 并行多实例（T23） | **契约已锁**（每核/每 AIV 一算子实例；禁单核×N）；aiv 探针已起，满卡实测待卡 |
| 设备向量 SHA3-256/512 换后端（T21 / SHA3hp） | **调研中，未换生产后端** |

---

## 3. 性能效果（现行数字）

### 3.1 NPU Σ Task Duration（910B3 · 2026-09-21 · SHA3 R4）

单位 µs；摘自现行 [`qa/pqc_operators_perf_910B3.md`](../../qa/pqc_operators_perf_910B3.md) §3（原台账 B2/B2s）。

#### ML-KEM-1024

| 算子 | cube Σus | aiv Σus | cube op/s≈ |
|------|--------:|--------:|------------:|
| PKE KeyGen | 585 | 779 | ~1710 |
| PKE Encrypt | 569 | 1205 | ~1756 |
| PKE Decrypt | 456 | 320 | ~2193 |
| KEM KeyGen | 685 | 842 | ~1461 |
| KEM Encaps | 608 | 1242 | ~1645 |
| KEM Decaps | **1086** | **1612** | **~921** |

#### 参数组缩放（cube Decaps）

| param | cube Decaps Σus | 相对 1024 |
|------:|---------------:|----------:|
| 512 | 545 | ~0.50× |
| 768 | 785 | ~0.72× |
| 1024 | 1086 | 1.00× |

**读图要点**（与 metrics 原文一致）：

- Encaps ≈ Encrypt + FO 尾；KEM KeyGen ≈ PKE KeyGen + H(ek)/拼 dk。  
- cube：KeyGen≈Encrypt → **KEM KeyGen 略贵于 Encaps**。  
- aiv：Encrypt 很贵 → **Encaps ≫ KEM KeyGen**。  
- **最重单算子**：各参数组均为 **Decaps**（Decrypt + 重加密 + FO）。

### 3.2 SIM Total tick（对照量级，非 ms）

Ops12 stable-1024（2026-09-17 Part A）cube 例：KeyGen ~1.03M、Encrypt ~1.00M、Decrypt ~0.62M、KEM KeyGen ~1.21M、Encaps ~1.07M、Decaps ~**1.75M** tick。  
与 NPU 排序大体同构（Decaps 最重）；**勿**把 tick 直接换算成 µs。

### 3.3 SHA3 R4 对 e2e 的影响

全 Ops12 36 档新旧 Σus：Δ% 中位 **+0.22%**、均值 ≈0、范围约 −1.6%～+2.2% → **耗时级 Task Duration 基本持平**。  
结论：共享库哈希微优化 **正确性/可维护性收益为主**；要拉开 Ops12 吞吐，需动 **更大占比段**（见 §4）。

### 3.4 积木级历史收益（说明「优化过什么」，勿与 §3.1 混比）

| 积木 | 量级印象 |
|------|----------|
| ByteEncode prefetch | 全链路一例约 **−9%** tick |
| CBD P2 | 探针约 **−46%** vs P1b |
| prep 双 AIV+Inline SHAKE | 纪要约 **−41%**（相对分片故障前） |
| NTT+内积融合 / 少 launch | 从多 launch、多 GM 往返收到 Ops12 亚毫秒档 |

---

## 4. 当前性能瓶颈在哪

按「有证据 → 推断 → 未做」分层；避免把正确性战役（挂死）与吞吐瓶颈混为一谈。

### 4.1 有 cycle / 剖面证据的

| 瓶颈 | 证据 | 含义 |
|------|------|------|
| **融合核 scalar / 跨核等待主导** | Decrypt 1-launch msopprof：vector0 **scalar ≈ 97%**；cube 利用率极低，大量 `scalar_wait_id*` | 再堆 Cube MMAD 吞吐也打不满；优先减 **握手与标量控制流**，或拆「真向量忙」与「等 peer」 |
| **SampleNTT / XOF 段哈希重** | Alg.7 note：瓶颈排序 **SHAKE 672B ≫ 解交织 ≫ rej** | Â 采样链上，Keccak 次数与 rate 策略仍是局部墙；微优化难回到早期 55k 档 |

### 4.2 从 Ops12 画像可稳定推断的

| 瓶颈 | 依据 |
|------|------|
| **Decaps 端到端最重** | = Decrypt + Encrypt 侧重加密 + FO；1024 cube ~1.09 ms，aiv ~1.61 ms |
| **aiv 路线 Encrypt/Encaps 偏贵** | 纯 AIV NTT/INTT 在写密文路径上不如 Cube MMAD；选型时不要「全 aiv」一刀切 |
| **设备 SHA3-256/512 仍是标量后端** | T21 未落地；KEM 尾 H(ek)/G/… 与 prep 哈希叠在标量 permute 上；R4 已挖标量峰，**向量 SHA3 才是下一阶** |
| **单算子内并行 ≠ 多实例吞吐** | 双 AIV / poly-batch 已用；满卡须 **blockDim=N 并行实例**（见 [`ML-KEM-满卡多实例吞吐模型.md`](ML-KEM-满卡多实例吞吐模型.md)）；单核×N 仅上界 |

### 4.3 工程 / 测量层（常被误当成「算子慢」）

| 项 | 说明 |
|----|------|
| Host launch / ACL / 拷贝 | Σ Task Duration **不含**完整 host_wall；系统级 QPS 还需另测（T-npu-throughput 多流仍开） |
| 单卡排队 | CANNLab 单卡时连接可并发、干活应串行；卡是硬瓶颈 |
| 防挂死同步 | SoftSync/GATE 为正确性付成本；**未沉机制前禁止为性能乱删 sync** |

### 4.4 下一步优化优先级（建议，非正式排期）

1. **剖面驱动减 scalar/wait**（Decrypt/Decaps 融合核）：在满频 msopprof 下对标 round_003，区分「真标量算」与「等 CrossCore」。  
2. **向量 SHA3/SHAKE 后端（T21）**：替换 `Sha3OneShot` 等门面后端，先打 hash-heavy 段再看 e2e。  
3. **按算子选路线**：Decrypt→aiv、Encaps/KeyGen→cube；或业务只交付单路线子集。  
4. **多 AI Core / 多 AIV 多实例（T23）**：`cube≤20` / `aiv≤40` 并行实例冲卡级 QPS；测 \(\eta=T_1/T_N\)，禁单核×N。  
5. **SampleNTT XOF 策略**：504B+lazy tail 等（正确性回归成本高，单独立项）。  
6. **勿期望**：再做一轮 Keccak 标量微优化就能让 Ops12 Decaps 明显掉到「半毫秒以下」。

---

## 5. 与打开项的对应

| ID | 与性能关系 |
|----|------------|
| **T-npu-throughput** | 多流 / 系统级 QPS；Σus→op/s 子集已有，全 Ops12 多流仍开 |
| **T23** | 每 AIC/AIV 一算子实例（满卡并行）；见满卡模型笔记 |
| **T21** | 设备 SHA3 向量化换后端 |
| **T-decrypt-hang / T2-npu-l18** | **正确性/可用性**；修好前性能数字不可对外当「可上线吞吐」 |

---

## 6. 相关入口（深读）

| 类型 | 路径 |
|------|------|
| 指标总表 | [`qa/pqc_operators_perf_910B3.md`](../../qa/pqc_operators_perf_910B3.md) |
| NPU 重测纪要 | [`qa/2026-09/2026-09-21-SHA3-R4-全量Ops12-NPU重测.md`](../../qa/2026-09/2026-09-21-SHA3-R4-全量Ops12-NPU重测.md) |
| Decrypt 剖面 | [`docs/history/perf/round_003_pke_decrypt_1launch/`](../history/perf/round_003_pke_decrypt_1launch/) |
| NTT / 融合 / CBD / Encode | 本目录 `MLKEM-NTT-*`、`F203-2s1e-*`、`F203-CBD-*`、`F203-ByteEncode12-*` |
| 打开项 | [`qa/TODO.md`](../../qa/TODO.md) |

---

**维护**：Ops12 数字变更时，先改 `qa/pqc_operators_perf_910B3.md`，再改本概况 §3；技术条目变更时回链对应 note，避免本文件膨胀成第二本教材。
