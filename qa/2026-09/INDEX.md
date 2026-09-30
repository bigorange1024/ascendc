# qa/2026-09

| 日期 | 纪要 |
|------|------|
| 2026-09-30 | [ML-DSA-44 Verify Expand](2026-09-30-ML-DSA-44-Verify-Expand.md)（`T-MLDSA-44-VERIFY` **Stop** · SIM accept **2102017** · main） |
| 2026-09-30 | [ML-DSA-44 Sign Expand](2026-09-30-ML-DSA-44-Sign-Expand.md)（`T-MLDSA-44-SIGN` **Stop** · SIM **6732003** · main） |
| 2026-09-30 | [ML-DSA-65 Verify 收束](2026-09-30-ML-DSA-65-Verify-aiv-ntt收束.md)（Host+Device · SIM accept **3433926** · CT Stop） |
| 2026-09-30 | [ML-DSA-65 Verify Expand + Host + Device](2026-09-30-ML-DSA-65-Verify-Expand与Host.md)（Host tg10×15；Device SIM accept **3433926**） |
| 2026-09-30 | [ML-DSA 多参数组规矩 · 44-KeyGen Expand](2026-09-30-ML-DSA多参数组规矩与44-KeyGen-Expand.md)（一算子一刀 · Skill 三联 · 现行 CT=`T-MLDSA-44-KEYGEN`） |
| 2026-09-30 | [ML-DSA-87 incubating→stable aiv-ntt](2026-09-30-ML-DSA87-incubating-aiv-ntt-customspec.md)（NPU mi=1/40 全绿 · KeyGen DataCopy · B3a lean） |
| 2026-09-29 | [DSA WireV2 + KEM 全算子满核 NPU 全量](2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md)（DSA SV · KEM 满核 · **Verify V3** aiv tick 5156544） |
| 2026-09-29 | [T23 KEM 多实例 Encaps/Decaps](2026-09-29-T23-KEM多实例Encaps与Decaps.md)（aiv+cube 探针脚手架 · CPU N=2；NPU 见全量纪要） |
| 2026-09-28 | [Gather-INTT 融合末乘](2026-09-28-Gather-INTT融合末乘.md)（`C-DSA-AIV-INTT` · CPU+SIM≈16123 · 禁 N-pass） |
| 2026-09-25 | [DSA KeyGen + KEM 满核实机](2026-09-25-DSA-KeyGen与KEM满核实机.md)（DSA ub/gm ΣTD · KEM aiv40/cube20 吞吐 · 合 main） |
| 2026-09-25 | [满卡多实例 T23 契约与探针](2026-09-25-满卡多实例T23契约与探针.md)（每 AIC/AIV 一实例；禁单核×N） |
| 2026-09-21 | [SHA3 R4 全量 Ops12 NPU 重测](2026-09-21-SHA3-R4-全量Ops12-NPU重测.md)（**36/36** · RT **6/6** · hang=0 · host-arch 门禁） |
| 2026-09-21 | [SHA3 R4 NPU 正确性 + lean ΣTD + 吞吐](2026-09-21-SHA3-R4-NPU正确性与吞吐.md)（hash-heavy 抽检；随后被全量重测覆盖） |
| 2026-09-18 | [stable Ops12 512/768 NPU 正确性+RT](2026-09-18-stable-ops12-512-768-NPU.md)（**24/24** · KEM RT **4/4** · Ascend910B3） |
| 2026-09-18 | [stable Ops12 512/768 `#交付#` + SIM](2026-09-18-stable-ops12-512-768-交付SIM.md) |
| 2026-09-17 | [incubating Ops12 NPU×10 + stable 晋级](2026-09-17-incubating-ops12-npu10-stable晋级.md)（NPU×10 · RT · **768 cube Encrypt 6/6** · 512 cube enc fixture · **T-npu-throughput** 待测） |
| 2026-09-16 | [incubating 双路线 NTT（cann-mix / aiv-only）](2026-09-16-incubating-ntt-cann-aiv.md) CPU+SIM 绿 |
| 2026-09-16 | [2s1e→frozen · sepolyvec8-ntt-k8→history](2026-09-16-examples-2s1e-freeze-nttk8-history.md) |
| 2026-09-16 | [examples 1024：KeyGen→history，Enc/Dec/KEM→frozen](2026-09-16-examples-1024-keygen-history-enc-frozen.md) |
| 2026-09-16 | [冻结 incubating ML-KEM-768/512 整包](2026-09-16-freeze-incubating-mlkem-768-512.md)（NPU Encaps/Decaps 卡死风险；探针树未迁） |
| 2026-09-14 | [ML-KEM 完整开发收尾清单](../graph-tests/ML-KEM-CLOSEOUT.md)（门禁已齐 → 文档入口 / history / examples 决策） |
| 2026-09-14 | [Ops12 NPU 编一次×30 + Σ Task Duration](2026-09-14-ops12-npu30-task-duration.md)（12/12 PASS · hang=0 · 按路线/PKE·KEM 分组表图 · KeyGen/Encaps 相对排序解读） |
| 2026-09-13 | [KeyGen/Decrypt/Decaps 双路线 1-launch 过夜](2026-09-13-kg-dec-dual-route-1launch-overnight.md) |
| 2026-09-13 | [dec_cann_ntt DN16/DP07 1-launch SIM](2026-09-13-dec_cann_ntt-DN16-DP07-1launch.md) |
| 2026-09-12 | [单 AIV 全向量 Encrypt/Encaps · SIM](2026-09-12-单AIV全向量-Encrypt-Encaps-SIM.md)（NPU 防挂死×30；**少 launch 收口** AIV=1 / cann-ntt=2 EN15+EP06；禁傻等） |
| 2026-09-12 | [单 AIV ML-KEM NTT 抽取与 SIM 对比](2026-09-12-单AIV-MLKEM-NTT抽取与SIM对比.md) |
| 2026-09-11 | [Encrypt+Encaps × cann-ntt · SIM-only 强完成（EN14→EP05）](2026-09-11-Encrypt-Encaps-cann-ntt-SIM战役计划.md) |
| 2026-09-11 | [Decrypt scalar · DS-H2 Prep 向量化强成功（Σ≈335µs≈0.74×）](2026-09-11-Decrypt-scalar-DS-H2-Prep向量化.md) |
| 2026-09-11 | [Decrypt scalar · DS-W0 基线复测（×30 / Σ≈455µs）](2026-09-11-Decrypt-scalar-DS-W0基线复测.md) |
| 2026-09-11 | [Decrypt scalar/握手优化 · 实验计划落盘](2026-09-11-Decrypt-scalar-握手优化-实验计划.md) |
| 2026-09-11 | [PKE Decrypt 单 launch · profiling 收口](2026-09-11-PKE-Decrypt-单launch-profiling收口.md) |
| 2026-09-10 | [Launch压缩 · D09/T30 · NPU 性能一览](2026-09-10-launch-reduce-D09.md) |
| 2026-09-10 | [HiDevLab WebIDE 主路径](2026-09-10-HiDevLab-WebIDE主路径.md) |
| 2026-09-09 | [Decrypt收口 · KeyGen NPU×30 · KB手册化+图推理重写](2026-09-09-Decrypt-Decaps-cannbot重建脚手架.md) |
| 2026-09-09 | [粘性挂探索收官 · 转向新写 __br-kem-2launch-sticky-1534](2026-09-09-粘性挂探索收官与转向新写__br-kem-2launch-sticky-1534.md) |
| 2026-09-09 | [reasoning-graph-skill 入 thirdparty · rg-encrypt 迁骨架](2026-09-09-reasoning-graph-skill入thirdparty.md) |
| 2026-09-08 | [Encrypt cannbot · 收口 + T27撞名修复 + 待重写Decaps](2026-09-08-Encrypt-cannbot重建脚手架.md) |
| 2026-09-08 | [防断连 · NPU-A/B __br-kem-2launch-sticky-1534](2026-09-08-防断连与NPU-AB投递__br-kem-2launch-sticky-1534.md) |
| 2026-09-08 | [Encrypt×cann-ntt 锁定 · 能力/工作模式/KB/DAG 底座](2026-09-08-Encrypt-cann-ntt文档底座.md) |
| 2026-09-07 | [NPU_SUITE · ENCRYPT-GAP · E17/E18 离线绿 · 上机待授权](2026-09-07-NPU套件单轮全绿与RxN.md) |
| 2026-09-07 | [Encrypt · 主控下发 ER03 · ER01/ER02 PASS](2026-09-07-Encrypt-cannbot与ER01交接.md) |
| 2026-09-06 | [Encrypt 无卡死：知识库+新图谱+开 E01](2026-09-06-Encrypt无卡死知识库与新图谱.md) |
| 2026-09-06 | [Encrypt 卡死重写 · T01–T07 / X15 · NPU 一次测套件](2026-09-06-Encrypt卡死重写T01与T02.md) |
| 2026-09-04 | [PKE Enc/Dec 实机短报 · 老挂点仍在](2026-09-04-PKE-EncryptDecrypt实机短报老挂点.md) |
| 2026-09-03 | [Encaps/Decaps 2-launch · Hostμ · **Decrypt hang 开图**](2026-09-03-Encaps-Decaps真2launch与GATE.md) |
| 2026-09-03 | [Encrypt 卡死 · 推理图谱 · toy 近目标](2026-09-03-Encrypt卡死图谱与toy近目标.md) · 同日追加 Decrypt 独立图谱 |
| 2026-09-02 | [实机 l18 粘性 · TRACE 107002 · Encaps/Decaps 安全拆分](2026-09-02-实机l18粘性与TRACE-107002.md) |
| 2026-09-01 | [有界演示 · 合稿删 · 方法论两阶段收口](2026-09-01-有界演示路径拓扑与合稿衔接片删除.md) |
| [2026-09-30-ML-DSA-44与65-KeyGen-aiv-ntt收束.md](2026-09-30-ML-DSA-44与65-KeyGen-aiv-ntt收束.md) | 44+65 KeyGen aiv-ntt Stop |
| [2026-09-30-ML-DSA-65-Sign-Expand.md](2026-09-30-ML-DSA-65-Sign-Expand.md) | 65-Sign Expand |
| [2026-09-30-ML-DSA-65-Sign-aiv-ntt收束.md](2026-09-30-ML-DSA-65-Sign-aiv-ntt收束.md) | 65-Sign Stop |
