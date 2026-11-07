# docs/specs — 规格与实施说明

定型前的**研究计划**、接口约定、**baseline-registry**、以及方法论机读文书（能力图谱 / 闭包表 / 现行推理图谱）。

| 子目录 / 文件 | 何时阅读 |
|---------------|----------|
| **[capability-graph/](capability-graph/INDEX.md)** | **能力图谱**台账 \(G,\Gamma\) + 能力闭包推理图 |
| **[closure-tables/](closure-tables/INDEX.md)** | **闭包表 CT**（method-math；先交表再写码）；现行 **`T-MLDSA-44-KEYGEN`** |
| **[reasoning-graphs/](reasoning-graphs/INDEX.md)** | **算子×平台优化技术 RG**（12 算子 × 910/950；技术推理链主线） |
| **[opt-knowledge/](opt-knowledge/INDEX.md)** | **910B3 / 950PR 优化实现知识库**（机读+人读；单核加速推理入口） |
| [`../rg-ascendc-engineering.yaml`](../rg-ascendc-engineering.yaml) | **全工程**工程反卡死/机制推理 DAG（共享底座） |
| [`../rg-mldsa44-keygen.yaml`](../rg-mldsa44-keygen.yaml) | **ML-DSA-44 KeyGen** 战役 RG（现行） |
| [`../rg-mldsa87-sign-internal.yaml`](../rg-mldsa87-sign-internal.yaml) | ML-DSA-87 Sign_internal 战役 RG（审计） |
| [fips204-mldsa44-parameter-card.md](fips204-mldsa44-parameter-card.md) | **ML-DSA-44 参数卡（实验草案）**：现行 KeyGen_internal · aiv-ntt |
| [fips204-mldsa87-parameter-card.md](fips204-mldsa87-parameter-card.md) | **ML-DSA-87 参数卡**：三算子收束审计 |
| [fips204-mldsa87-aiv-ntt-baseline-registry.md](fips204-mldsa87-aiv-ntt-baseline-registry.md) | ML-DSA-87 aiv-ntt KeyGen/Sign/Verify 交付 golden 登记（2026-09-30 stable 晋级） |
| [fips204-mldsa65-aiv-ntt-baseline-registry.md](fips204-mldsa65-aiv-ntt-baseline-registry.md) | ML-DSA-65 aiv-ntt golden 登记（incubating；liboqs CPU 绿；NPU 待） |
| [fips204-mldsa44-aiv-ntt-baseline-registry.md](fips204-mldsa44-aiv-ntt-baseline-registry.md) | ML-DSA-44 aiv-ntt golden 登记（incubating；liboqs CPU 绿；NPU 待） |
| [fips205-slhdsa-internal-baseline-registry.md](fips205-slhdsa-internal-baseline-registry.md) | **FIPS 205 SLH-DSA internal** KeyGen/Sign/Verify 契约与性能发布口径（2026-10-22） |
| [fips205-slhdsa-shake128-parameter-card.md](fips205-slhdsa-shake128-parameter-card.md) | SLH-DSA-SHAKE-128 参数卡（实验草案） |
| [fips204-mldsa-incubating-liboqs-promotion-gate.md](fips204-mldsa-incubating-liboqs-promotion-gate.md) | **incubating 44/65/87 ↔ liboqs 晋级门禁**（CPU/SIM 旁证已绿；NPU 待；44/65 stable 见晋级计划） |
| [`../notes/F204-ML-DSA-44-65-stable晋级计划.md`](../notes/F204-ML-DSA-44-65-stable晋级计划.md) | **44/65 stable 晋级执行计划**（D0–D5；写出审计；禁擅自 push） |
| [ascendc/INDEX.md](ascendc/INDEX.md) | AscendC 多核 tiling、融合算子 Host 配参规范 |
| [fips203-mlkem1024-pke-keygen-baseline-registry.md](fips203-mlkem1024-pke-keygen-baseline-registry.md) | Alg.13 PKE KeyGen 交付 golden / KAT 计算块登记（2026-07-20 补登记） |
| [fips203-mlkem1024-pke-encrypt-baseline-registry.md](fips203-mlkem1024-pke-encrypt-baseline-registry.md) | Alg.14 Encrypt 交付 golden / KAT 计算块登记 |
| [fips203-mlkem1024-pke-decrypt-baseline-registry.md](fips203-mlkem1024-pke-decrypt-baseline-registry.md) | Alg.15 PKE Decrypt 交付 golden / KAT 计算块登记（2026-07-20 补登记） |
| [fips203-mlkem1024-kem-keygen-baseline-registry.md](fips203-mlkem1024-kem-keygen-baseline-registry.md) | Alg.19 KEM KeyGen 交付 golden / KAT 计算块登记 |
| [fips203-mlkem1024-kem-encaps-baseline-registry.md](fips203-mlkem1024-kem-encaps-baseline-registry.md) | Alg.20 KEM Encaps 交付 golden / KAT 计算块登记 |
| [fips203-mlkem1024-kem-decaps-baseline-registry.md](fips203-mlkem1024-kem-decaps-baseline-registry.md) | Alg.21 KEM Decaps 交付 golden / KAT 计算块登记 |
| [fips203-mlkem512-parameter-card.md](fips203-mlkem512-parameter-card.md) | **ML-KEM-512 参数卡（已锁）**：S-1 / T-B2 / `-k2`；**P0–P3 完成**；Ops12 stable 已晋级 2026-09-18（SIM；NPU 延后） |
| [fips203-mlkem512-p1-gap-and-cases.md](fips203-mlkem512-p1-gap-and-cases.md) | **ML-KEM-512 P1** 缺项对照（补缺图）与必建用例表（已定稿；P2/P3 已实现） |
| [fips203-mlkem512-pke-keygen-baseline-registry.md](fips203-mlkem512-pke-keygen-baseline-registry.md) | Alg.13（k=2）registry · Ops12 stable 现行交付 2026-09-18 |
| [fips203-mlkem512-pke-encrypt-baseline-registry.md](fips203-mlkem512-pke-encrypt-baseline-registry.md) | Alg.14（k=2）registry · Ops12 stable 现行交付 2026-09-18 |
| [fips203-mlkem512-pke-decrypt-baseline-registry.md](fips203-mlkem512-pke-decrypt-baseline-registry.md) | Alg.15（k=2）registry · Ops12 stable 现行交付 2026-09-18 |
| [fips203-mlkem512-kem-keygen-baseline-registry.md](fips203-mlkem512-kem-keygen-baseline-registry.md) | Alg.19（k=2）registry · Ops12 stable 现行交付 2026-09-18 |
| [fips203-mlkem512-kem-encaps-baseline-registry.md](fips203-mlkem512-kem-encaps-baseline-registry.md) | Alg.20（k=2）registry · Ops12 stable 现行交付 2026-09-18 |
| [fips203-mlkem512-kem-decaps-baseline-registry.md](fips203-mlkem512-kem-decaps-baseline-registry.md) | Alg.21（k=2）registry · Ops12 stable 现行交付 2026-09-18 |
| [fips203-mlkem768-parameter-card.md](fips203-mlkem768-parameter-card.md) | **ML-KEM-768 P0 参数卡**（已锁：T-B / `-k3` / CT / PKE+KEM exp） |
| [fips203-mlkem768-p1-gap-and-cases.md](fips203-mlkem768-p1-gap-and-cases.md) | **ML-KEM-768 P1** 缺项对照（补缺图）与必建用例表（已定稿） |
| [fips203-mlkem768-pke-keygen-baseline-registry.md](fips203-mlkem768-pke-keygen-baseline-registry.md) | Alg.13（k=3）registry；E13 incubating CPU/SIM 已验证（2026-07-26） |
| [fips203-mlkem768-pke-encrypt-baseline-registry.md](fips203-mlkem768-pke-encrypt-baseline-registry.md) | Alg.14（k=3）registry；E14 incubating CPU/SIM 已验证（2026-07-26） |
| [fips203-mlkem768-pke-decrypt-baseline-registry.md](fips203-mlkem768-pke-decrypt-baseline-registry.md) | Alg.15（k=3）registry；E15 incubating CPU/SIM 已验证（2026-07-26） |
| [fips203-mlkem768-kem-keygen-baseline-registry.md](fips203-mlkem768-kem-keygen-baseline-registry.md) | Alg.19（k=3）registry；E19 incubating CPU/SIM + AscendC-only roundtrip 已验证（2026-07-26） |
| [fips203-mlkem768-kem-encaps-baseline-registry.md](fips203-mlkem768-kem-encaps-baseline-registry.md) | Alg.20（k=3）registry；E20 incubating CPU/SIM + AscendC-only roundtrip 已验证（2026-07-26） |
| [fips203-mlkem768-kem-decaps-baseline-registry.md](fips203-mlkem768-kem-decaps-baseline-registry.md) | Alg.21（k=3）registry；E21/E21ct incubating accept/reject CPU/SIM + AscendC-only roundtrip 已验证（2026-07-26） |

---

## baseline-registry 约定

- 路径：`docs/specs/<主题>-baseline-registry.md`
- 登记已验证的 API、LUT、数据来源；生成 golden 的计算内核**不得**超出登记表。
- 缺项时 Agent **须停下**请用户补全（见 Rule）。
- **晋级硬卡点**：执行 `#交付#` / `#验收#`（`exp-*` → `stable-*`）**之前**须已定稿并进本 INDEX（见 **ascendc-delivery** Skill）。

---

## 维护

新增 spec 或 registry → 在本表登记。
