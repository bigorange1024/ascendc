# qa — 遗留事项总表

跨会话跟踪未关闭事项。刷新时须同步：**当日** `qa/YYYY-MM/YYYY-MM-DD-….md`（同日仅一篇，追加章节）+ **`qa/YYYY-MM/INDEX.md`** + **本文件**。

**最近刷新**：2026-11-03（**T-950pr-batch-annotate 关闭** · PR #33 · 重编正确性 **18/18**；整仓打开项见下表，勿用 Agent 会话 TODO 冒充）

---

## 里程碑：PKE 三段 + KEM KeyGen/Encaps/Decaps 交付（已完成）

| 算法 | stable 算子 | 关闭项 | SIM tick（登记） |
|------|-------------|--------|------------------|
| Alg.13 KeyGen | [`stable-fips203-mlkem-pke-keygen-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-keygen-k4/) | T13h | **542393** |
| Alg.14 Encrypt | [`stable-fips203-mlkem-pke-encrypt-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-encrypt-k4/) | T14a | **627590** |
| Alg.15 Decrypt | [`stable-fips203-mlkem-pke-decrypt-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-decrypt-k4/) | T15a | **283290** |
| Alg.19 KEM KeyGen | [`stable-fips203-mlkem-kem-keygen-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-kem-keygen-k4/) | T19f | **706633** |
| Alg.20 KEM Encaps | [`stable-fips203-mlkem-kem-encaps-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-kem-encaps-k4/) | T19g | **721119** |
| Alg.21 KEM Decaps（交付） | [`stable-fips203-mlkem-kem-decaps-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-kem-decaps-k4/) | T19h+T19i | **1041906** |
| Alg.21 KEM Decaps（CT 专题） | [`stable-fips203-mlkem-kem-decaps-ct-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-kem-decaps-ct-k4/) | T19h-ct | D**286866**+E**763780** |

闭环默认：`scripts/roundtrip_pke_batch.sh` → PKE 三段 **stable cube-ntt**；`scripts/roundtrip_kem_keygen_encaps_decaps.sh` → KEM 设备闭环（**无 `-ct`** stable Decaps）。**办公室 KEM↔liboqs 交叉验证（推荐）**：[`scripts/stable_kem_liboqs_roundtrip.sh`](../scripts/stable_kem_liboqs_roundtrip.sh)（三件套 **stable（无 `-ct`）**；每次 `urandom`→liboqs→同字节喂 AscendC；**CPU×1+SIM×1 都绿才算数**）。KAT：`liboqs_kem_encaps_batch.sh` / `liboqs_kem_decaps_batch.sh`（默认 **无 `-ct`** stable）。预研副本：`examples/incubating/ml-kem/ml-kem-1024/{aiv,cube}-ntt/`。

**07-14 已落地（非打开项）**：PKE/KEM **默认哈希 RNG**（`library/shared/fips203_host_rng/`；`SEED_D=` 仍可定点）；`add_custom` **`-r/-v`**；PKE/KEM `-r sim` **默认 `SIM_DIRECT=1`**（勿手写）。

---

## 打开项（按优先级）

**主线现状（2026-11-03）**：**v1.0 基线**仍在。**性能表只认 910B3**。950 批处理注释/format（**T-950pr-batch-annotate**）已关 · PR #33 待 merge。CANNLab 910B3 重测已写回 by-route **§7**/§8 与 `_910B3` §4 Cube KeyGen（**旧 incubating 表7已归档**）。DSA shard 有正收益；KEM Â **仍不宜默认开**。文档债见 **T-f205-impl-doc**。

**用户钉（2026-10-08，仍有效）**：打开项主线仍是 (1) **单核多用例/流水**；(2) **方法论文档化 / 讲义**。2026-10-21 追加：**F205 实现原理/流程**须在文档化与方案介绍时补齐。

| 优先级 | ID | 事项 | 状态 |
|--------|-----|------|------|
| **P1** | **T-pipeline** | **单核多用例 / 流水**：在同一 AI Core 或 AIV 上重叠多份算子（或系统多流 QPS），相对现行「1 launch × MULTI_INST、每核 1 份完整算子」的满核模型。契约底见 [`ML-KEM-满卡多实例吞吐模型.md`](../docs/notes/ML-KEM-满卡多实例吞吐模型.md)（满核 ΣTD 已采：KEM §4 · DSA §6）。**当前无可行思路**；禁把「单核时间×N」当吞吐，禁空转上机硬抠。 | **打开 · 待研究** |
| **P1** | **T-colleague-brief** | **方法论文档化 / 同事向讲义**：$\mathrm{Dep}^*$ / 缺项 / $\mathrm{CT}$ / 写码许可；与领导 v4 短讲分轨。先定中文 title/abstract（2026-08-18）；**材料未做**。含原 **T-bootstrap**（底层首用例月级耗时能否压——方法外，勿承诺）。做方案介绍时 **须连带** **T-f205-impl-doc**。 | **待定** |
| **P2** | **T-f205-impl-doc** | **FIPS205 实现原理与流程说明（文档债）**：实现侧（stable V1/V2、SHAKE/SHA2、表 7.x/8.x、分片 flag、Host shard 禁 SyncAll、liboqs 对照口径）**先告一段落**；后续做**文档化 / 方案介绍**时，须补一版可读的**实现原理 + 端到端流程**（勿只堆 ΣTD 表）。素材入口：[`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md) §7/§8 · [`2026-10-20-FIPS205-多核单用例-两版实现计划.md`](2026-10/2026-10-20-FIPS205-多核单用例-两版实现计划.md) · [`2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md`](2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md) · `examples/stable/slh-dsa/`。 | **打开 · 文档化时做** |
| **P2** | **T-f203-204-reuse-f205** | **FIPS203 / FIPS204 套用 F205**。SIM + **910B3 NPU** 分片口径已写回 by-route；余下**文档化**。 | **打开 · 仅文档化** |
| **P2** | **T-mldsa-stable-shard-dirs** | **ML-DSA stable 多核单用例目录**：sibling **`aiv-ntt-shard/`**；**KEM Â 不做**。纪要 [`2026-11-02-MLDSA-stable多核单用例目录决策.md`](2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md)。**已拷齐 9 树**；**CANNLab 910B3 NPU 单例 18/18** → by-route **§7**（与产物核对一致；`_910B3`/叶 INDEX 已交叉链）。余下：建议补 CPU/SIM 全量验收。禁改既有 `aiv-ntt`/`cube-ntt`。 | **有条件关闭 · 树+NPU表齐 / CPU·SIM 未全报** |

### 待测缺口（按口径 · 2026-11-02 收束 · 仍有效）

规则：**1-launch → ΣTD**；**多-launch → `T_pipe`**。**发布表 SoC = 仅 910B3**。

| 项 | 状态 |
|----|------|
| F204 DSA `T_pipe` @16 ×9 | **已采 910B3** · [`…910B3重测…`](2026-11/2026-11-02-CANNLab-910B3重测-F203204作废清单.md) |
| F204 DSA `T_pipe` N=4/8 扫点 | **已采 910B3**（推荐仍 N=16） |
| F203 KEM Â `T_pipe` + lean ×9 | **已采 910B3** · **不宜默认开** |
| KEM Â T_io 对照 | **已采 910B3** |
| KEM §4 Cube KeyGen lean | **已采 910B3** · 已盖 `_910B3` §4 |
| KEM Â cube / CBD·matvec；T-pipeline 上机 | **不做**（未立项 / 无设计） |

### 已关闭（2026-11-03）

| ID | 摘要 |
|----|------|
| **T-950pr-batch-annotate** | 950 批处理树中文注释 + format（`SortIncludes: Never`）· include 顺序修复 · PR [#33](https://github.com/bigorange1024/ascendc/pull/33) · 重编设备 `.so` 后正确性 **18/18** · COMPARE/Product 同 PR。纪要 [`2026-11-03-950批处理注释format与整仓TODO刷新.md`](2026-11/2026-11-03-950批处理注释format与整仓TODO刷新.md)。**待 merge #33** |

### 已关闭（2026-11-02）

| ID | 摘要 |
|----|------|
| **T-950pr-suite-all-perf** | 950PR `suite-all` **144/144** · [`PERF-950PR-2026-11-02.md`](../ascend950-tests/PERF-950PR-2026-11-02.md) · artifacts `hidevlab-950pr-perf-suite-all-20261102-101604/` |
| **T-remeasure-910b3** | CANNLab 910B3 全量重测 A–E · 当时 by-route §7/§8 + §4 Cube KeyGen 写回（旧 incubating 表7 迁 [归档](2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)；现行 by-route **§7**/§8 = stable shard + KEM Â） |

### T-pipeline — 备注（非执行清单）

- **已完成、勿混进本项**：满核多实例 ΣTD（每核 1 路完整算子）——见 perf §4/§6 / 原 T23。  
- **本项才是缺口**：单核内多用例重叠、流水线、或 Host 多流系统级 QPS——**尚无设计**。  
- 原 **T-npu-throughput**「多流 QPS」并入本项；有思路前不拆刀、不上机。  
- **非本项、短期也不做**：Cube Sign 满核 η（约 0.83–0.89）——拒采环 + SyncAll 锁步 + N>1 串行 BAT，**短期无可抠办法**（2026-10-08 用户钉）。

---

## 暂缓 / 待拍板

> 空。SHA3hp（原 T21）等已迁关闭「不再做」。

> **说明**：原 **T9**（AscendC 查阅索引）、**T22**（`pqc_operators_perf_910B3.md`）属仓库长期维护习惯，**不算 TODO 打开项**，不在本表跟踪。

---

## 已关闭

| ID | 事项 | 关闭日 |
|----|------|--------|
| **T-950pr-batch-annotate** | 950 批处理中文注释 + format + include 修复 · PR #33 · 重编正确性 18/18 | 2026-11-03（**完成**；待 merge #33） |
| **T-950pr-suite-all-perf** | 950PR suite-all 144/144 · PERF 18 行主表 | 2026-11-02（**完成**） |
| **T-remeasure-910b3** | CANNLab 910B3 全量重测写回 by-route | 2026-11-02（**完成**） |
| **T-f205-orch-metric** | SHAKE+SHA2 六参数 × KeyGen/Sign/Verify 全部接入预构造 Model-RI 图；ON/图 V2 correctness+ΣTD **72/72 PASS**；非 profiler `T_io` 3 轮中位全矩阵入 [`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md)（当时 C.0；**现行表 9**），最大波动 4.84% | 2026-10-21（**完成**） |
| **T-decrypt-hang** | PKE Decrypt fused 实机卡死线 | 2026-10-08（**不再做**） |
| **T-decrypt-fused-hang** | stable decrypt prod input-only 卡死线 | 2026-10-08（**不再做**） |
| **T2-npu-l18** | Encaps/Decaps `l18_l19` SynchronizeStream | 2026-10-08（**不再做**；诊断已冻） |
| **T2-npu** | PKE/KEM NPU 实机验收残留 | 2026-10-08（**不再做**；Ops12/满核已采；hang 线同上） |
| **T6f** | Alg.19 KeyGen CPU flaky | 2026-10-08（**不再做**；隔离后未再现） |
| **T21** | SHA3hp → 设备 SHA3-256/512 AscendC | 2026-10-08（**不再做**；分析结论已有，不拍板替换） |
| **T-WebViz** | 方法论网页可视化 | 2026-10-08（**不再做**；讲义/文档化见打开项 T-colleague-brief） |
| **T-bootstrap** | 底层首用例月级耗时 | 2026-10-08（**并入** T-colleague-brief 待定；勿承诺） |
| **T23** | 满核多实例（每核 1 路） | 2026-10-08 ΣTD 完成；**2026-10-26** KEM 满核已迁 stable+T_io 代码，§4 **表数字待上机**重测替换 |
| **T-npu-throughput** | 单实例/满核 op/s 表 | 2026-10-08（**完成**入 perf；多流 → **T-pipeline**） |
| **T7** | FIPS 204 / ML-DSA 跨域样例 | 2026-10-08（**完结**：aiv/cube stable CPU/SIM/NPU） |
| **T512** / **T768** | ML-KEM-512/768 Ops12 stable | 2026-09-18（已关闭；表内保留断链行意 → 见下历史） |
| **T-lead-brief** | 领导短讲 CASE-002 v4 | 2026-08-18 |
| **T2-npu-env** | 实机 env 适配 | 2026-08-19（已合入） |
| **T7-cube-npu-507057** | Cube NPU `507057`：`GetUserWorkspace` 未 `SetSysWorkspaceForce` → 用户区 `0x1000000`；修后 KeyGen/Sign/Verify 复验绿；纪要 [`2026-10-07-…507057根因与修复`](2026-10/2026-10-07-ML-DSA-cube-NPU-507057根因与修复.md) | 2026-10-07 |
| **T7-cube-npu-matrix** | ML-DSA NPU 正确性矩阵（HiDevLab 910B3）：AIV×9 PASS · Cube 初测 9/9 FAIL（`507057`）→ 已修 9/9；入 [`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md) §6；**未**晋级 stable | 2026-10-07 |
| **T7-mldsa-npu-lean** | ML-DSA 单实例 lean ΣTD×18（44/65/87 × KG/Sign/Ver × aiv+cube）：`MLDSA_LEAN_DONE pass=18 fail=0` · stamp `mldsa_npu_lean_20261007T112111Z` · 表入 §6（**禁 wall_sec**） | 2026-10-07 |
| **T7-mldsa-aiv-fullchip** | ML-DSA AIV 满核 N=40 lean（44/65/87 × KG/Sign/Ver · stable）：表入 §5；Cube 满核未脚手架 | 2026-10-07 |
| **T7-sign-mi-packsig** | Sign-44/65 满核 golden：`PackSig` 标量 GM 写 → 本地+`CopyWordsToGm`；复验 N=1/4/40 PASS；87 同修 | 2026-10-07 |
| **T7-cube-stable** | ML-DSA cube-ntt → stable：9 树落盘 · CPU+SIM 24/24 · NPU N=1/20 lean 18/18（入 §5/§6）· [`F204-ML-DSA-cube-ntt-stable晋级计划.md`](../docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md) · artifacts `2026-10-07-mldsa-cube-stable-cpu-sim` + `2026-10-08-mldsa-stable-cube-fullchip` | 2026-10-08 |
| **T7-cube-inc** | ML-DSA cube-ntt incubating Write：44/65/87 × KeyGen/Sign/Verify 落树 · CPU+SIM ACVP · CT Stop；性能入 [`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md) §2；**未**做 NPU / **未**晋级 stable | 2026-10-06 |
| **T22-archive** | 旧 [`active_metrics_summary.md`](../docs/history/notes/qa-active-metrics-summary-2026-10.md) 迁 `docs/history/notes/`；Ascend 910B3 性能表 [`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md)（T22 改指此文件，持续维护） | 2026-10-06 |
| **T2a** | 写 `docs/specs/fips203-mlkem1024-keygen-plan.md` | 2026-10-06（**不做**：Ops12 已交付，计划文过时） |
| **T3** | 他人 AscendC 代码引入流程 | 2026-10-06（**不做**） |
| **T4** | 换机后可选重编 liboqs（OpenSSL） | 2026-10-06（**不做**：`clone-thirdparty` / `build-liboqs` 已够用） |
| **T12** | exp-k4 增强：liboqs 系数对照、mixPass profiling、NPU | 2026-10-06（**不做**：correctness 树已 frozen） |
| **T2-npu-link** | 剩余绝对路径 `ln -sfn` | 2026-10-06（**不做**） |
| **T10** | 行 18 内积 lazy reduction | 2026-10-06（**不做**） |
| **T13d** | R5 向量 compact 独立探针 | 2026-10-06（**不做**；生产标量 compact） |
| **T13e** | alg7 微优化（DataCopy/ROM） | 2026-10-06（**不做**） |
| **T13f** | alg7 504B+lazy tail tick 优化 | 2026-10-06（**不做**） |
| **T512-glue-c** | Encrypt `r` 误用 η2→η1=3 补缺；D14/E14/E20 + liboqs-512 Encaps `c`/`K` CPU+SIM max=0；W4+glue **完成**；未建 stable-512 | 2026-07-27 |
| **T512-W4-glue** | ML-KEM-512 W4：E13–E21ct customspec+CPU+SIM 全绿；AscendC RT PASS；liboqs 初验 K 齐 c 未齐（继任 **T512-glue-c**） | 2026-07-27 |
| **T512-W3-D21ct** | ML-KEM-512 W3：D21ct KEM Decaps CT device；`dk_kem(1632)+c(768)` → `K(32)`；CT 默认 `decaps_2session`；accept CPU/SIM max=0，SIM tick **570707**（D**163069**+E**407638**）；reject CPU/SIM `K=J(z‖c)` 且 `reject≠accept`，SIM tick **571369**（D**163025**+E**408344**）；根无 stray dump | 2026-07-27 |
| **T512-W3-D21** | ML-KEM-512 W3：D21 KEM Decaps device（delivery，非 `-ct`）；`dk_kem(1632)+c(768)` → `K(32)`；默认 `decaps_1session`；accept CPU/SIM max=0，SIM tick **571206**（D**163145**+E**408061**）；reject CPU/SIM `K=J(z‖c)`，SIM tick **570547**（D**163109**+E**407438**）；根无 stray dump | 2026-07-27 |
| **T768-W3** | ML-KEM-768 P2/W3：D19 KEM KeyGen + D20 Encaps + D21 Decaps + D21ct CT device 全部 CPU+`SIM_DIRECT=1` sim 绿；W3 device 闭环完成，下一步转 W4 incubating customspec | 2026-07-26 |
| **T768-W4** | ML-KEM-768 W4 incubating：E13–E15 PKE + E19–E21ct KEM 全部 customspec + CPU + `SIM_DIRECT=1` sim 绿；E21 tick accept **820230** / reject **822500**；E21ct tick accept **826115** / reject **825836**；未建 stable-768，下一步 registry + roundtrip | 2026-07-26 |
| **T768-glue** | ML-KEM-768 incubating 后续胶水：六份 baseline-registry 按 E13–E21ct 绿线补登记；新增 [`scripts/exp_kem768_liboqs_roundtrip.sh`](../scripts/exp_kem768_liboqs_roundtrip.sh)（当前 AscendC-only，liboqs helper 仍为 1024）；CPU×1 PASS，SIM×1 PASS，均含 accept max=0 与 reject `J(z‖c)` spot-check；未建 stable-768 | 2026-07-26 |
| **T768-W3-D21ct** | ML-KEM-768 P2/W3：D21ct KEM Decaps CT device；`dk_kem(2400)+c(1088)` → `K(32)`；CT 默认 `ASCENDC_SIM_HOST_MODE=decaps_2session`；accept CPU/SIM max=0，SIM tick **826458**（D**220868**+E**605590**）；reject CPU/SIM `K=J(z‖c)` 且 `reject≠accept`，SIM tick **823002**（D**220680**+E**602322**）；根无 stray dump；D21 delivery 默认保持 `decaps_1session` | 2026-07-26 |
| **T768-W3-D21** | ML-KEM-768 P2/W3：D21 KEM Decaps device（delivery，非 `-ct`）；`dk_kem(2400)+c(1088)` → `K(32)`；Phase-D=D15 k3 Decrypt，Phase-E=D14-shaped re-encrypt+FO；CPU+`SIM_DIRECT=1` sim 全绿，tick **818285**（D**220767**+E**597518**）；合法 `K` max=0，reject CPU/SIM `K=J(z‖c)` | 2026-07-26 |
| **T768-W3-D20** | ML-KEM-768 P2/W3：D20 KEM Encaps device；SIM 2 / CPU 5；`ek_kem(1184)+m(32)` → `c(1088)+K(32)`；CPU+`SIM_DIRECT=1` sim 全绿，tick **592129**；`c`/`K` max=0 | 2026-07-26 |
| **T768-W3-D19** | ML-KEM-768 P2/W3：D19 KEM KeyGen device；2 launch（D13 prep → compute+Alg.16 tail）；CPU+`SIM_DIRECT=1` sim 全绿，tick **510775**；`ek_kem`/`dk_kem` max=0 | 2026-07-26 |
| **T768-W2** | ML-KEM-768 P2/W2：D13 KeyGen · D14 Encrypt · D15 Decrypt device；CPU+`SIM_DIRECT=1` sim 全绿，tick D13 **373426** / D14 **507605** / D15 **222032** | 2026-07-26 |
| **T768-W1** | ML-KEM-768 P2/W1：B4 SampleNTT · B5 polyvec6 NTT/INTT · B6 multiply/inner；CPU+`SIM_DIRECT=1` sim 全绿 | 2026-07-26 |
| **T768-W0** | ML-KEM-768 P2/W0：B1 compress · B2 byteencode · B3 CBD η=2；CPU+SIM 全绿 | 2026-07-26 |
| **T2** | Decaps device SIM **单库合库 + 默认 1-session**（`prepare_dec_shim`；D**286803**+E**745925**；E3 仍绿）；NPU 实机另见 **T2-npu** | 2026-07-17 |
| **T20** | 活跃用例详细中文注释补课 Wave1–5（跳过 `frozen/`/`add_custom/`/`vendor/`/`thirdparty/`） | 2026-07-15（Wave 2026-07-10 已齐；自打开项迁出） |
| **T19f** | incubating KEM KeyGen → `#交付#` [`stable-…-kem-keygen-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-kem-keygen-k4/) · SIM **706633** | 2026-07-14 |
| **T19g** | incubating KEM Encaps → `#验收#` [`stable-…-kem-encaps-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-kem-encaps-k4/) · SIM **721119** · KAT **10+3** | 2026-07-15 |
| **T19i** | Decaps `fo_only`→`l18_l19`（SIM 4→3）：pass-fix + exp + stable；KAT/roundtrip ✓ | 2026-07-20 |
| **T19h** | incubating KEM Decaps → `#交付#` [`stable-…-kem-decaps-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-kem-decaps-k4/) · SIM **1032762** · KAT **10+3** · roundtrip ✓ | 2026-07-20 |
| **T2b/T5** | PKE/KEM 六份 `*-baseline-registry` 齐；晋级硬卡点入 ascendc-delivery Skill | 2026-07-20 |
| **T13b** | fork `vec-k4-v2`→**vec-k4-v3**（V3 预采样 + 设备 `a_hat`） | 2026-07-20（**已取代**：[`stable-…-pke-keygen-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-keygen-k4/) / KEM KeyGen 已是 prep 设备 Â+V3 + compute 2s1e；无需再维护独立 v3 探针） |
| **T11** | **2s1e** 探针/exp → `examples/stable/` 单独晋级 | 2026-07-20（**已取代**：2s1e 已随 KeyGen `compute/` 定型；不另开裸 2s1e stable） |
| **T6** | Alg.19 KeyGen correctness 路标 | 2026-07-20（**冻结** [`frozen-fix-…-alg19-…-correctness-k4`](../ascendc-tests/frozen/frozen-fix-f203-alg19-kem-keygen-correctness-k4/)；继任 stable + pass-fix device） |
| **T7a** | Alg.20 Encaps correctness 路标 | 2026-07-20（**冻结** [`frozen-fix-…-alg20-…-correctness-k4`](../ascendc-tests/frozen/frozen-fix-f203-alg20-kem-encaps-correctness-k4/)；继任 stable + pass-fix device） |
| **T7c** | Alg.21 Decaps correctness 路标 | 2026-07-20（**冻结** [`frozen-fix-…-alg21-…-correctness-k4`](../ascendc-tests/frozen/frozen-fix-f203-alg21-kem-decaps-correctness-k4/)；继任 stable + pass-fix device） |
| **T7b** | alg14 correctness `run.sh` 资源友好化 | 2026-07-10（correctness 探针已冻结；stable Encrypt 已有 SKIP_REBUILD） |
| **T15c** | 冻结 [`fix-f203-alg14/15-*-correctness-k4`](../ascendc-tests/frozen/) → 引用改 stable Encrypt/Decrypt | 2026-07-10 |
| **T15a** | Alg.15 Decrypt **`#交付#`**：[`stable-fips203-mlkem-pke-decrypt-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-decrypt-k4/) · KAT×10+1 · roundtrip×10+1 · `DECRYPT_DIR` 默认 stable · **PKE 三段齐备** | 2026-07-10 |
| **T15b** | Alg.15 Decrypt 优化探针 PASS：[`pass-fix-f203-alg15-pke-decrypt-device-k4`](../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg15-pke-decrypt-device-k4/) · 单 kernel + 尾融合 · SIM ~**283k** · 自 `fix-…` 改名 | 2026-07-09 |
| **T14a** | Alg.14 Encrypt **`#交付#`**：[`stable-fips203-mlkem-pke-encrypt-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-encrypt-k4/) · liboqs KAT CPU×10+SIM×1 · roundtrip CPU×10+SIM×1 · baseline-registry · 自 exp 复制晋级 | 2026-07-09 |
| **T14a-exp** | Alg.14 Encrypt **examples 预研**：[`exp-fips203-mlkem-pke-encrypt-k4`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-pke-encrypt-k4/) · customspec + vendor 自包含 · I/O 仅 ek+m+coins→c · CPU+SIM `c` max=0 · SIM tick **627614** · 路线 11 LUT ROM **关闭** | 2026-07-09 |
| **T17-next** | Alg.14 **全链设备 Encrypt** PASS + 晋级：[`pass-fix-f203-alg14-pke-encrypt-device-k4`](../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg14-pke-encrypt-device-k4/) · I/O 对齐 Alg.14 · CPU+SIM `c` max=0 · SIM **2 launch 626139** | 2026-07-08 |
| **T17** | Alg.14 compute+tail PASS：[`pass-fix-f203-alg14-lines2-24-encrypt-compute-tail-k4`](../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg14-lines2-24-encrypt-compute-tail-k4/) · SIM 1 launch **154781** tick | 2026-07-08 |
| **T14b** | liboqs PKE 三阶段交叉验证：[`scripts/liboqs_pke_vs_ascendc.sh`](../scripts/liboqs_pke_vs_ascendc.sh)；`SEED_D=20260619` CPU+SIM max=0；根因 **`Compress_5` `(1<<26)`** | 2026-07-01 |
| **T16** | PKE device round-trip：[`scripts/roundtrip_pke_encrypt_decrypt.sh`](../scripts/roundtrip_pke_encrypt_decrypt.sh) KeyGen→Encrypt→Decrypt；CPU+SIM **max=0** | 2026-06-30 |
| **T15** | Decrypt G4：[`frozen-fix-f203-alg15-pke-decrypt-correctness-k4`](../ascendc-tests/frozen/frozen-fix-f203-alg15-pke-decrypt-correctness-k4/)（2026-07-10 冻结；交付继任 stable；**仍作** alg21 `vendor_sync` G4 源） | 2026-06-30 |
| **T14** | Encrypt G5：[`frozen-fix-f203-alg14-pke-encrypt-correctness-k4`](../ascendc-tests/frozen/frozen-fix-f203-alg14-pke-encrypt-correctness-k4/)（2026-07-10 冻结；交付继任 stable；**仍作** alg20/21 `vendor_sync` G5 源） | 2026-06-30 |
| **T13h** | KeyGen prep **双 AIV 并行 Â**：[`pass-fix-f203-alg13-device-keygen-k4`](../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg13-device-keygen-k4/) SIM **542339** + KAT；晋级 [`stable-fips203-mlkem-pke-keygen-k4`](../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-keygen-k4/) | 2026-06-29 |
| **T13g** | Alg.13 行 3–7（16×`Â`）：[`pass-fix-f203-alg13-lines3-7-a-hat-k4`](../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg13-lines3-7-a-hat-k4/) CPU+SIM ✅ | 2026-06-28 |
| **T13c** | Alg.7 单 poly SampleNTT：[`pass-fix-f203-alg7-sample-ntt-k4`](../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg7-sample-ntt-k4/) 功能完成 | 2026-06-24 |
| **T13a-v** | 设备预采样 V3：[`pass-fix-f203-alg13-lines8-15-se-k4`](../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg13-lines8-15-se-k4/) PASS | 2026-06-26 |
| **T13a-c** | 链式探针 8–17 | 合入 T13a-v |
| **T13a** | 阶段一a 标量 | → [`frozen-fix-f203-alg13-se-device-scalar-k4`](../ascendc-tests/frozen/frozen-fix-f203-alg13-se-device-scalar-k4/) |
| **T13i** | Phase A 全链 benchmark | → [`frozen-fix-f203-alg13-device-presample-a-hat-k4`](../ascendc-tests/frozen/frozen-fix-f203-alg13-device-presample-a-hat-k4/) |
| **T11i** | exp KeyGen 自包含交付 | 2026-06-28 |
| **T11j** | `backup-project.sh` 恢复与扩展 | 2026-06-28 |
| **T2d** | KeyGen D1 golden / liboqs KAT 布局 | 2026-06-28 |
| **T2c** | exp-mlkem1024 目录 | 由 [`exp-fips203-mlkem-pke-keygen-k4`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-pke-keygen-k4/) 承担 |
| **T2e** | KeyGen D2 cpu/sim/KAT | 2026-06-29（**NPU 未测** → 并入 T2） |
| **T8** | 2026-06-09 验收口径 / NTT launch / SHA3 拍板 | 2026-06-09 |
| **T1** | Rule/Skill 与目录结构落地 | 2026-06-08 |
| — | liboqs 0.15.0 clone + 编译 + ML-KEM/ML-DSA test | 2026-06-08 |
| T11a | vec-k4-v2 阶段 A–D UB 融合；v1 冻结 | 2026-06-18 |
| T11b | vec-k4-v2 中文注释 + 编译修复 | 2026-06-18 |
| T11c | exp-k4 customspec + 预研实现 PASS | 2026-06-18 |
| T11d | byteencode12 prefetch 合入 v2（77958 tick） | 2026-06-19 |
| T11e | `f203-ntt-phase-a-fsm` 归档 frozen | 2026-06-19 |
| T11f | exp-k4 ByteEncode prefetch 同步（77996 tick） | 2026-06-19 |
| T11g | 块紧凑 S0 路线否决 | 2026-06-19 |
| **T18** | `liboqs_pke_ref_mlkem1024` encrypt/decrypt：链入 `ml_kem_1024_ref` `.o` + fips202 shim + `liboqs-internal.a`（非改名问题；hidden 不进 dynsym） | 2026-07-28 |

---

## 维护

关闭项只追加、不删历史行。新增打开项分配简短 ID（T14 后继已用 T14a/T14b；Decrypt 交付为 T15a；T18 已于 2026-07-28 关闭）。
