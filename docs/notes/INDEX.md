# docs/notes — 定稿技术总结

> **2026-09-15**：cannbot-rebuild / hang-rewrite 笔记已迁 [`../history/notes/`](../history/notes/INDEX.md)；旧图谱见 [`../history/reasoning-graphs/`](../history/reasoning-graphs/INDEX.md)。

**本目录唯一职责**：原理层技术总结与平台知识库（数学/不变量/可复用模式 + 可选案例附录）。  
**写法**：[技术总结写作模板.md](技术总结写作模板.md)；归档约定见 Rule [`ascendc-development.mdc`](../../.cursor/rules/ascendc-development.mdc)（`docs/notes` 写作质量）  

**讨论过程** → `qa/`；**实现方案** → 用例目录 `INTEGRATION_PLAN.md`；**未定稿调研** → [`docs/research/`](../research/INDEX.md)。

## 版本基线

| 文件 | 说明 |
|------|------|
| [v2.0-baseline.md](v2.0-baseline.md) | **现行封版**（2026-11-03）：编程收口 · tag `v2.0` · 此后主线=文档 |
| [v1.0-baseline.md](v1.0-baseline.md) | 2026-10-08：KEM+DSA stable 端到端 · tag `v1.0`（不改写） |

---

## Encrypt 实机无卡死（主线知识库）

| 文件 | 说明 |
|------|------|
| [Encrypt-实机无卡死-知识库.md](Encrypt-实机无卡死-知识库.md) | **探索期知识库**；停既有 l18 debug；收官包 → [`research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/`](../research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/INDEX.md) |

## 950PR 战役台账（Cube / ExpandA）

| 文件 | 说明 |
|------|------|
| [rg-950-pqc-mi1-战役INDEX.md](rg-950-pqc-mi1-战役INDEX.md) | 单 AIV MI=1 大战序 INDEX（KEM P3-S · DSA EXHAUST） |
| [rg-950-cube-mi1-kb.md](rg-950-cube-mi1-kb.md) | Cube MI=1 KB（KEM 双 AIV EXIT；链到 ExpandA） |
| [rg-950-dsa65-cube-expanda-kb.md](rg-950-dsa65-cube-expanda-kb.md) | **DSA-65 双 AIV ExpandA** · **H1=P3-S**（2026-11-11） |
| [rg-950-dsa65-cube-expanda-实验流程.md](rg-950-dsa65-cube-expanda-实验流程.md) | ExpandA 战役流程 / 门禁 / 停点 |
| [rg-950-cube-multicore-实验计划.md](rg-950-cube-multicore-实验计划.md) | Cube + 多核实验计划 |
| [`evidence-950-cube-mc/`](evidence-950-cube-mc/) | 上机证据（含 `c-s65-a-h1-*`） |

## ML-DSA / F204

| 文件 | 说明 |
|------|------|
| [F204-ML-DSA-多参数组-aiv-ntt-工作模式.md](F204-ML-DSA-多参数组-aiv-ntt-工作模式.md) | **规矩**：一算子一刀；formal-method+RG+cannbot；参数影响分析；Reviewer |
| [F204-ML-DSA-44-65-stable晋级计划.md](F204-ML-DSA-44-65-stable晋级计划.md) | **44/65 → stable**：先文档后代码再测；写出审计；禁擅自 push；NPU 不阻塞落树 |
| [F204-ML-DSA-44-KeyGen-参数影响与缺项.md](F204-ML-DSA-44-KeyGen-参数影响与缺项.md) | **T-MLDSA-44-KEYGEN** Expand：44 vs 87 影响 · Missing · 禁硬套 |
| [F204-ML-DSA-44-Sign-参数影响与缺项.md](F204-ML-DSA-44-Sign-参数影响与缺项.md) | **T-MLDSA-44-SIGN** Expand：γ₁=2¹⁷ + γ₂=/88 双叉 |
| [F204-ML-DSA-44-Verify-参数影响与缺项.md](F204-ML-DSA-44-Verify-参数影响与缺项.md) | **T-MLDSA-44-VERIFY** Expand：γ₁=2¹⁷ + γ₂=/88 · 挂靠 44-Sign 积木 |
| [F204-ML-DSA-65-KeyGen-参数影响与缺项.md](F204-ML-DSA-65-KeyGen-参数影响与缺项.md) | **T-MLDSA-65-KEYGEN** Expand：η=4 · (6,5) |
| [F204-ML-DSA-65-Verify-参数影响与缺项.md](F204-ML-DSA-65-Verify-参数影响与缺项.md) | **T-MLDSA-65-VERIFY** Expand：γ₁/γ₂ 同 87 · 维数/τ/ω/ĉ |
| [F204-ML-DSA-Zq-算术探针设计.md](F204-ML-DSA-Zq-算术探针设计.md) | **C-DSA-MOD-Q** Host 标量（q=8380417）；≠ f203 Barrett-3329 |
| [F204-ML-DSA-NTT-契约与探针设计.md](F204-ML-DSA-NTT-契约与探针设计.md) | **C-DSA-AIV-NTT** / **C-DSA-AIV-INTT** / **C-DSA-CUBE-NTT** 自包含抽离 |
| [F204-ML-DSA-cube-Sign-波与44探针设计.md](F204-ML-DSA-cube-Sign-波与44探针设计.md) | W3：Sign cube 波 · 44 首刀设计 |
| [F204-ML-DSA-cube-Verify-波与44探针设计.md](F204-ML-DSA-cube-Verify-波与44探针设计.md) | W4：Verify cube 波 · 44→65→87 设计与实证摘要 |
| [F204-ML-DSA-cube-Verify-工程教训.md](F204-ML-DSA-cube-Verify-工程教训.md) | Verify cube 相位机 / inline / γ 双叉 / Host Â |
| [F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md](F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md) | 单用例 SIM tick：cube vs aiv（KeyGen/Sign/Verify） |
| [F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md](F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md) | ≥10/8 真机：同向量清单 · 采集序 · cube NPU 开闸债 |
| [F204-ML-DSA-cube-ExpandA-910B3重测计划.md](F204-ML-DSA-cube-ExpandA-910B3重测计划.md) | **DONE** · 910B3 Cube SV ExpandA 重测（`…T052734Z` · 12/12） |
| [F204-ML-DSA-cube-ExpandA-950PR重测计划.md](F204-ML-DSA-cube-ExpandA-950PR重测计划.md) | **DONE** · 950PR Cube SV ExpandA 重测（`20261111T111507Z` · N=28 · 12/12） |
| [`qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](../../qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md) | **钉** · 单用例 AIV 主 / shard 辅 / Cube 对照（910=950） |
| [F204-ML-DSA-优化方法.md](F204-ML-DSA-优化方法.md) · [PDF](F204-ML-DSA-优化方法.pdf) | **T-f204-opt-docs** 首稿（910 先单核 AIV；图草图） |
| [`qa/2026-11/2026-11-12-F204优化文写法钉.md`](../../qa/2026-11/2026-11-12-F204优化文写法钉.md) | F204 写法：模板 · 母语学术 · 910 叙述顺序 |
| [F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md](F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md) | DSA cube-ntt 战役：1 MIX=1 用例；算子序 KeyGen→Sign→Verify；**W4 Stop** |
| [F204-ML-DSA-cube-KeyGen-实现过程分析.md](F204-ML-DSA-cube-KeyGen-实现过程分析.md) | KeyGen cube Expand：调用点 / tile 饱腹 / **CUBE-INTT Missing** |
| [F204-ML-DSA-cube-INTT-探针设计.md](F204-ML-DSA-cube-INTT-探针设计.md) | W1：`C-DSA-CUBE-INTT` · **仿 NTT 换 LUT** |
| [F204-ML-DSA-cube-KeyGen-44-探针设计.md](F204-ML-DSA-cube-KeyGen-44-探针设计.md) | W2：`C-DSA44-KEYGEN-CUBE` **tests_ok**（1-launch MIX · tick 1929816） |
| [F204-ML-DSA-cube-KeyGen-65-87-参数影响.md](F204-ML-DSA-cube-KeyGen-65-87-参数影响.md) | W2：65/87 相对 44 参数影响；KeyGen 波齐 |
| [F204-ML-DSA-Gather-INTT-融合末乘实验.md](F204-ML-DSA-Gather-INTT-融合末乘实验.md) | Gather-INTT 融 f 入末层；消 N-pass；`C-DSA-AIV-INTT` |
| [F204-ML-DSA-向量与标量改造实验计划.md](F204-ML-DSA-向量与标量改造实验计划.md) | 对照 F203：V1 Reduce32 / V2 点积 A/B；SHA3/pack 本波冻结 |
| [F204-ML-DSA-arith-vec-kb.md](F204-ML-DSA-arith-vec-kb.md) | **arith-vec 知识库**；配套 [`rg-mldsa87-sign-internal.yaml`](../rg-mldsa87-sign-internal.yaml) `D-ARITH-W1` |
| [F204-ML-DSA-KeyGen采样-aiv-ntt探针设计.md](F204-ML-DSA-KeyGen采样-aiv-ntt探针设计.md) | **C-DSA-SAMPLE-KEYGEN** Host ExpandS η=2；**route=aiv-ntt** 命名 |
| [F204-ML-DSA-KeyGen-PACK与HostKEYGEN-aiv-ntt.md](F204-ML-DSA-KeyGen-PACK与HostKEYGEN-aiv-ntt.md) | **C-DSA-PACK-KEY** + **C-DSA87-KEYGEN**；ACVP；SIM；**+2026-09-30 NPU MULTI_INST / pk DataCopy**；**+2026-10-02 sk/ok 同族** |
| [F204-ML-DSA-Sign_internal-边界与业界实践.md](F204-ML-DSA-Sign_internal-边界与业界实践.md) | **C-DSA-SIGN-BOUNDARY**：Alg.2 vs Alg.7；业界 GPU/HSM/OpenSSL；拍板 NPU=`Sign_internal` |
| [F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md](F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md) | **T-MLDSA-87-SIGN** aiv-ntt 分阶方案；Dep*/Missing；P0–P4 |
| [F204-ML-DSA-87-Sign-自动驾驶协议.md](F204-ML-DSA-87-Sign-自动驾驶协议.md) | **实现↔验收 subagent** 闭环；队首推进表；G1–G8 |
| [F204-ML-DSA-87-Verify_internal-边界与查缺.md](F204-ML-DSA-87-Verify_internal-边界与查缺.md) | **C-DSA-VERIFY-BOUNDARY** · 能力查缺 · CT=`T-MLDSA-87-VERIFY` **Stop**（审计） |
| [F204-ML-DSA-87-Verify_internal-aiv-ntt实现方案.md](F204-ML-DSA-87-Verify_internal-aiv-ntt实现方案.md) | Verify Host→Device 分阶；单核调优；禁 incubating/stable |
| [F204-ML-DSA-向量与标量改造实验计划.md](F204-ML-DSA-向量与标量改造实验计划.md) | F204 对照 F203：V1–V3 / E1–E4 / X1–X5；W0–W5；微探针 A/B 门禁 |
| [F204-ML-DSA-向量与标量改造-验收报告.md](F204-ML-DSA-向量与标量改造-验收报告.md) | **Acceptance**：W1 ADOPT 证据充分；Verdict `PASS_WITH_NITS`（RG/台账文案 nit） |

## SLH-DSA / F205

| 笔记 | 用途 |
|------|------|
| [F205-SLH-DSA-SHAKE-128-冷启动参数影响与缺项.md](F205-SLH-DSA-SHAKE-128-冷启动参数影响与缺项.md) | Host 冷启动 Expand（`T-SLHDSA-SHAKE-128-HOST` · Stop） |
| [F205-SLH-DSA-SHAKE-向量化缺项与方法.md](F205-SLH-DSA-SHAKE-向量化缺项与方法.md) | **批哈希向量化**：可批切面 · MinimalFill · SIM 实验 E1–E5 · CT=`T-SLHDSA-SHAKE-VEC` |

## ML-KEM / F203

| 文件 | 说明 |
|------|------|
| [F203-ML-KEM-优化方法.pdf](F203-ML-KEM-优化方法.pdf) / [`.tex`](F203-ML-KEM-优化方法.tex) | **T-f203-opt-docs**：910 先单核 AIV；**FwdNtt=AscendC Gather+向量 API**（非标量 CT）；[`.md`](F203-ML-KEM-优化方法.md) 仅入口 |
| [T-stable-on-950-适配与RegTensor评估.md](T-stable-on-950-适配与RegTensor评估.md) | **T-stable-on-950**：stable→950 适配阶段（R0）vs RegTensor 提速（非快改；R1+） |
| [ML-KEM-优化技术与性能瓶颈概况.md](ML-KEM-优化技术与性能瓶颈概况.md) | **历史概况**（2026-09）；对外叙事改读上一行 |
| [ML-KEM-满卡多实例吞吐模型.md](ML-KEM-满卡多实例吞吐模型.md) | **T23 契约** + **2026-09-29 实机满核表**（KeyGen/Encaps/Decaps ×aiv+cube）；禁单核×N；个位 op/s |
| [MLKEM-NTT-实现总结.md](MLKEM-NTT-实现总结.md) | Tag5T **数学契约**、poly-batch 约束 |
| [MLKEM-NTT-向量与标量实现指南.md](MLKEM-NTT-向量与标量实现指南.md) | 2s1e **设备实现**、Gather 禁令范围 |
| [F203-ByteEncode12-prefetch技术总结.md](F203-ByteEncode12-prefetch技术总结.md) | ByteEncode₁₂ **prefetch**、Alg.13 输入契约、encode-only tick |
| [F203-CBD-eta2-性能优化技术总结.md](F203-CBD-eta2-性能优化技术总结.md) | Alg.8 CBD η=2 **P0–P2**；锚点 [`pass-fix-f203-alg8-cbd-eta2-k4`](../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg8-cbd-eta2-k4/) |
| [F203-2s1e-NTT内积UB融合技术总结.md](F203-2s1e-NTT内积UB融合技术总结.md) | NTT+内积 UB 融合；§6 tick 含 **77958** 全链路 |
| [F203-innerproduct-k4-技术总结.md](F203-innerproduct-k4-技术总结.md) | NTT 域内积 4×4×1、布局契约 |
| [F203-merged-kyber-MIX路线技术总结.md](F203-merged-kyber-MIX路线技术总结.md) | merged_kyber MIX（**frozen**，原理） |
| [merged-kyber-poly-batch-NTT技术总结.md](merged-kyber-poly-batch-NTT技术总结.md) | poly-batch NTT、单 TPipe |
| [NTT-Matmul路线废弃说明.md](NTT-Matmul路线废弃说明.md) | NTT 内 `Matmul<>` 判决 |
| [F203-Alg7-SampleNTT-单poly技术总结.md](F203-Alg7-SampleNTT-单poly技术总结.md) | **Alg.7 SampleNTT**（[`pass-fix-f203-alg7-sample-ntt-k4`](../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg7-sample-ntt-k4/)）：单 poly `â[256]`、672B XOF、rej、~80k tick |
| [F203-Alg7-PhaseA-向量化技术总结.md](F203-Alg7-PhaseA-向量化技术总结.md) | Phase A **全链 benchmark**（已冻结 [`frozen-fix-f203-alg13-device-presample-a-hat-k4`](../../ascendc-tests/frozen/frozen-fix-f203-alg13-device-presample-a-hat-k4/)）：A-v4 反模式、tick 表 |
| [F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md](F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md) | KeyGen prep **双 AIV**、SHAKE **ProcessInline**；§4.1 **CPU SUCCESS / 2AIC+4AIV 误读** |
| [F203-KeyGen-prep-Pipe细同步技术总结.md](F203-KeyGen-prep-Pipe细同步技术总结.md) | prep **PipeBarrier** 窄化（Opt-5 CBD 合入） |
| [F203-KeyGen-exp交付示例技术总结.md](F203-KeyGen-exp交付示例技术总结.md) | **exp-fips203-mlkem-pke-keygen-k4** 自包含交付、唯一路径、KAT/SIM 验收 |
| [F203-Alg15-Decrypt-2launch编排技术总结.md](F203-Alg15-Decrypt-2launch编排技术总结.md) | **Alg.15 Decrypt** 2-launch 正确性切分原理；**生产已是 1-kernel**（[`pass-fix-…-device-k4`](../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg15-pke-decrypt-device-k4/) / [`exp-…-decrypt-k4`](../../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-pke-decrypt-k4/)）；文首 2026-07-09 注 |
| [F203-Compress-Decompress-向量实现指南.md](F203-Compress-Decompress-向量实现指南.md) | **Compress/Decompress_d** 向量路径（Barrett d=4/5、cast_div d=10/11、Decompress 统一 int32）；探针 `pass-f203-*-d-vec-k4` |
| [F203-Compress-Decompress-统一整数舍入技术总结.md](F203-Compress-Decompress-统一整数舍入技术总结.md) | **`2^37/q` 统一 C + `y=2^(37-d)` 消分母**；CT 友好、全 d 纯 int 向量；**§8 业界对比与选型** |
| [F203-Alg14-Encrypt-compute-tail-PASS技术总结.md](F203-Alg14-Encrypt-compute-tail-PASS技术总结.md) | **Alg.14 行 2/16–24** compute+pack **PASS** 探针；c=c₁‖c₂；SIM 1 launch；全链 Encrypt 基线 |
| [F203-Alg14-Encrypt-交付口径-CPU辅助与SIM主参考.md](F203-Alg14-Encrypt-交付口径-CPU辅助与SIM主参考.md) | **Encrypt 交付权重**：无 NPU 时 **SIM 主参考**、CPU 仅辅助；stable 门禁与 `golden_v` 边界 |
| [F203-ByteEncode-ByteDecode-d-向量与标量选型.md](F203-ByteEncode-ByteDecode-d-向量与标量选型.md) | **ByteEncode/ByteDecode_d** 宏分层（VEC=0/1/2）、tail **Compress 向量 + Encode 标量 pack**、VEC=2 实验不采纳、Decrypt 链 |
| [F203-PKE-liboqs交叉验证与Compress定点技术总结.md](F203-PKE-liboqs交叉验证与Compress定点技术总结.md) | **PKE L2 liboqs** oracle、`Compress_d` 定点 bias（d=5 `(1<<26)`） |
| [F203-KEM-Alg19-KeyGen设备全链技术总结.md](F203-KEM-Alg19-KeyGen设备全链技术总结.md) | **Alg.19 KEM KeyGen**；device [`pass-fix-…-device-k4`](../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg19-kem-keygen-device-k4/)；历史 correctness **已冻结**（[`FROZEN.md`](../../ascendc-tests/frozen/frozen-fix-f203-alg19-kem-keygen-correctness-k4/FROZEN.md)） |
| [F203-ML-KEM-external-vs-internal与liboqs随机性.md](F203-ML-KEM-external-vs-internal与liboqs随机性.md) | **FAQ**：Alg.16/17 vs 19/20；liboqs `keypair`/`*_derand`；当前 stable=internal；改非 internal≈核上 RNG 外壳 |
| [F203-KEM-Alg20-Encaps设备全链技术总结.md](F203-KEM-Alg20-Encaps设备全链技术总结.md) | **Alg.20 KEM Encaps**；stable [`stable-…-kem-encaps-k4`](../../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-kem-encaps-k4/) · device [`pass-fix-…-encaps-device-k4`](../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg20-kem-encaps-device-k4/) |
| [F203-KEM-Alg21-Decaps设备全链与SIM单session技术总结.md](F203-KEM-Alg21-Decaps设备全链与SIM单session技术总结.md) | **Alg.21 KEM Decaps**；交付 device [`pass-fix-…-device-k4`](../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg21-kem-decaps-device-k4/) · CT 专题 [`pass-fix-…-device-ct-k4`](../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg21-kem-decaps-device-ct-k4/)；历史 correctness **已冻结**（[`FROZEN.md`](../../ascendc-tests/frozen/frozen-fix-f203-alg21-kem-decaps-correctness-k4/FROZEN.md)） |
| [F203-Encrypt-compute-行18-19-UB驻留技术总结.md](F203-Encrypt-compute-行18-19-UB驻留技术总结.md) | **Alg.14 compute** 内积→INTT **UB 驻留**、MIX GATE 握手、SIM 标量/MTE 可见性；[`pass-fix-f203-alg14-lines2-18-19-21-encrypt-compute-k4`](../../ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-alg14-lines2-18-19-21-encrypt-compute-k4/) |
| [Decrypt-cannbot-rebuild-capability-inventory.md](../history/notes/Decrypt-cannbot-rebuild-capability-inventory.md) | **Decrypt/Decaps 重建**积木与缺口（DG1–DG7）；禁抄 T25–T27/alg15/21 |
| [Decrypt-cannbot-rebuild-work-mode.md](../history/notes/Decrypt-cannbot-rebuild-work-mode.md) | Decrypt/Decaps 主控↔subagent 工作模式 · cannbot 路由 |
| [Decrypt-cannbot-rebuild-kb.md](../history/notes/Decrypt-cannbot-rebuild-kb.md) | **归档指针** → ascendc-engineering-kb |
## AscendC 平台工程

| 文件 | 说明 |
|------|------|
| [ascendc-engineering-kb.md](ascendc-engineering-kb.md) | **全工程唯一写码 KB**：机制 / 证伪 / 权衡 / 假绿阶梯 / 开路径检查单（对齐推理图） |
| [AscendC-MULTI_INST-标量GM写丢32B-知识库.md](AscendC-MULTI_INST-标量GM写丢32B-知识库.md) | **MULTI_INST≥2**：标量 `__gm__ uint8` 写丢整颗 32B（pk/sk/ok 同族）；Local+DataCopy；expect=0 假绿 |
| [ascendc-DataCopy与数据搬运知识库.md](ascendc-DataCopy与数据搬运知识库.md) | DataCopy / MTE / 32B block；**§5.6 MULTI_INST 标量 GM 写出** |
| [ascendc-TQue与Pipe框架知识库.md](ascendc-TQue与Pipe框架知识库.md) | TQue / Pipe |
| [KeyGen-cannbot-rebuild-capability-inventory.md](../history/notes/KeyGen-cannbot-rebuild-capability-inventory.md) | KeyGen **积木运营表**（KG1–KG7；非推理正文） |
| [KeyGen-cannbot-rebuild-work-mode.md](../history/notes/KeyGen-cannbot-rebuild-work-mode.md) | KeyGen 角色/分流（KB/DAG 指向工程文件） |
| [KeyGen-cannbot-rebuild-kb.md](../history/notes/KeyGen-cannbot-rebuild-kb.md) | **归档指针** → ascendc-engineering-kb |
| [MIX-Decrypt-Decaps-反卡死拓扑技术总结.md](MIX-Decrypt-Decaps-反卡死拓扑技术总结.md) | **案例附录**（三核拓扑）；写码以工程 KB 为准 |
| [MIX-Encrypt-Encaps-反卡死拓扑技术总结.md](MIX-Encrypt-Encaps-反卡死拓扑技术总结.md) | **案例附录**（Encrypt/Encaps 拓扑）；写码以工程 KB 为准 |
| [Encrypt-cannbot-rebuild-kb.md](../history/notes/Encrypt-cannbot-rebuild-kb.md) | **归档指针** → ascendc-engineering-kb |
| [`docs/specs/reasoning-graphs/INDEX.md`](../specs/reasoning-graphs/INDEX.md) | **现行主线**：算子×910/950 优化技术推理图（24 张） |
| [kb-pqc-opt-910B3.md](kb-pqc-opt-910B3.md) | **910B3 PQC 优化知识库**（人读）；机读 [`../specs/opt-knowledge/kb-pqc-opt-910B3.yaml`](../specs/opt-knowledge/kb-pqc-opt-910B3.yaml) |
| [kb-pqc-opt-950PR.md](kb-pqc-opt-950PR.md) | **950PR PQC 优化知识库**（单核加速推理入口）；机读 [`../specs/opt-knowledge/kb-pqc-opt-950PR.yaml`](../specs/opt-knowledge/kb-pqc-opt-950PR.yaml) |
| [rg-950-regtensor-single-op-实验列表.md](rg-950-regtensor-single-op-实验列表.md) | **Encaps-768 单 AIV**：目标 10%/砖块 20%；B·R·H 分支列表（权威） |
| [rg-950-regtensor-single-op-实验过程设计.md](rg-950-regtensor-single-op-实验过程设计.md) | 同上：TASK/FEEDBACK；**每刀刷新 KB+RG 再排刀** |
| [rg-950-regtensor-single-op-kb.md](rg-950-regtensor-single-op-kb.md) | 战役 KB（人话精炼；失败优先；导演每刀刷新） |
| [`docs/rg-ascendc-engineering.yaml`](../rg-ascendc-engineering.yaml) | **全工程**机制/反卡死推理 DAG（共享底座） |
| [`docs/rg-ascendc-engineering.viz.html`](../rg-ascendc-engineering.viz.html) | 可视化（`scripts/rg_viz.py`） |
| [`docs/rg-mldsa87-sign-internal.yaml`](../rg-mldsa87-sign-internal.yaml) | **ML-DSA-87 Sign_internal** 战役 RG（边界+分阶；历史战役） |
| [`docs/specs/capability-graph/rg-capability-base.yaml`](../specs/capability-graph/rg-capability-base.yaml) | 能力闭包推理底座（含 `D-DSA-NPU-SIGN-INTERNAL`） |

## AscendC 平台

| 文件 | 说明 |
|------|------|
| [ascendc-DataCopy与数据搬运知识库.md](ascendc-DataCopy与数据搬运知识库.md) | MTE、API 谱系、搬运方法论 |
| [ascendc-TQue与Pipe框架知识库.md](ascendc-TQue与Pipe框架知识库.md) | TPipe/TQue/TBuf、event≤8 |
| [AscendC-CAModel-SIM-funckey与单session约束知识库.md](AscendC-CAModel-SIM-funckey与单session约束知识库.md) | **SIM `aclrtLaunchKernel` 507000 病根**（R1 AIV-only `func_key ≤ 4` / R2 单 ACL session + `aclrtSynchronizeStream`）；P1–P6 可复用模式；案例 [`stable-fips203-mlkem-pke-encrypt-k4`](../../examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-pke-encrypt-k4/) `at_r5` 落地 |
| [AscendC-CPU与SIM实现分叉开发指南.md](AscendC-CPU与SIM实现分叉开发指南.md) | **强制** `ASCENDC_BUILD_CPU/SIM` + `ASCENDC_SIM_HOST_MODE` 全仓登记；§4.1 新代码写法；附录 A/B 案例 |
| [AscendC-多核MatMul-tiling技术总结.md](AscendC-多核MatMul-tiling技术总结.md) | 多 AIC `SetSingleShape`（frozen 探针） |
| [AscendC多环境运行纪要.md](AscendC多环境运行纪要.md) | **WSL / Cloud / 真机**：三档 cpu|sim|npu、`runtime_env`、Clang `-Werror`、SIM dump 分轨 |

## Encrypt cannbot 重建（方法脚手架；非算子交付）

| 文件 | 说明 |
|------|------|
| [Encrypt-cannbot-rebuild-capability-inventory.md](../history/notes/Encrypt-cannbot-rebuild-capability-inventory.md) | Alg.14/Encaps 积木；**G1–G5 已关**；禁抄索引 |
| [Encrypt-cannbot-rebuild-work-mode.md](../history/notes/Encrypt-cannbot-rebuild-work-mode.md) | 主控设计 + subagent 编码；cannbot 路由；实验环 |
| [Encrypt-cannbot-rebuild-kb.md](../history/notes/Encrypt-cannbot-rebuild-kb.md) | **归档指针** → ascendc-engineering-kb |
| [MIX-Encrypt-Encaps-反卡死拓扑技术总结.md](MIX-Encrypt-Encaps-反卡死拓扑技术总结.md) | **案例附录**；机制/决策以工程 KB + yaml 为准 |
| [`docs/rg-ascendc-engineering.yaml`](../rg-ascendc-engineering.yaml) | **全工程**机读推理 DAG |
| [`docs/rg-ascendc-engineering.viz.html`](../rg-ascendc-engineering.viz.html) | `python3 scripts/rg_viz.py` |
| [`docs/rg-mldsa87-sign-internal.yaml`](../rg-mldsa87-sign-internal.yaml) | Sign_internal 战役 RG |
| [`docs/history/reasoning-graphs/rg-encrypt-cannbot-rebuild.yaml`](../history/reasoning-graphs/rg-encrypt-cannbot-rebuild.yaml) | **归档指针** |
| [`graph-tests/INDEX.md`](../../graph-tests/INDEX.md) | 试验场索引（一刀一目录） |

## Encrypt 卡死重写（归档可读 · SIM 加压暂停）

| 文件 | 说明 |
|------|------|
| [Encrypt-hang-rewrite-kb.md](../history/notes/Encrypt-hang-rewrite-kb.md) | **旧线知识库**：SynchronizeStream 卡死；配套 [`rg-encrypt-hang-rewrite.yaml`](../history/reasoning-graphs/rg-encrypt-hang-rewrite.yaml) |

## Encrypt × 单 AIV 全向量（SIM 完成 · 2026-09-12）

| 文件 | 说明 |
|------|------|
| [Encrypt-aiv-vector-kb.md](Encrypt-aiv-vector-kb.md) | **本线知识库**：AIV-only、全 AscendC、多 AIV=多任务 |
| [Encrypt-aiv-vector-capability-inventory.md](Encrypt-aiv-vector-capability-inventory.md) | Alg.14/20 能力清单（DEVICE_FULL） |
| [`docs/specs/reasoning-graphs/rg-encrypt-aiv-vector.yaml`](../specs/reasoning-graphs/rg-encrypt-aiv-vector.yaml) | 推理图谱 |
| [`graph-tests/aiv-kem-vector-sim/ASSETS.md`](../../graph-tests/aiv-kem-vector-sim/ASSETS.md) | **代码资产清单** |
| [`graph-tests/aiv-kem-vector-sim/`](../../graph-tests/aiv-kem-vector-sim/INDEX.md) | Encrypt/Encaps 试验场 |

## Encrypt × cann-ntt Host 编排（正交线 · 2026-09-08）

| 文件 | 说明 |
|------|------|
| [Encrypt-cann-ntt-capability-inventory.md](Encrypt-cann-ntt-capability-inventory.md) | Alg.14 **基础能力清单**（积木/禁抄/缺口） |
| [Encrypt-cann-ntt-workmode.md](Encrypt-cann-ntt-workmode.md) | **工作模式**（主控/subagent/cannbot） |
| [Encrypt-cann-ntt-kb.md](Encrypt-cann-ntt-kb.md) | **本线知识库**；配套 [`rg-encrypt-cann-ntt.yaml`](../specs/reasoning-graphs/rg-encrypt-cann-ntt.yaml)；试验场 [`graph-tests/enc_cann_ntt/`](../../graph-tests/enc_cann_ntt/) |


## 治理与模板

| 文件 | 说明 |
|------|------|
| [研究路线与frozen治理.md](研究路线与frozen治理.md) | frozen 判决书语义；禁止抄码 |
| [技术总结写作模板.md](技术总结写作模板.md) | 新建 note 的结构模板 |

---

## 维护

新增定稿 → 在本表登记；遵循原理优先、案例附录。
| [F204-ML-DSA-65-Sign-参数影响与缺项.md](F204-ML-DSA-65-Sign-参数影响与缺项.md) | **T-MLDSA-65-SIGN** Expand |
