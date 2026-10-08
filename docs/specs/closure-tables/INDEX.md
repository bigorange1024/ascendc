# docs/specs/closure-tables — 闭包表（CT）

每次「先交闭包表再写码」的机读 CT（原称 method card）。  
Skill：`.cursor/skills/formal-method/` · 说明：`docs/research/method-math-Skill写法与使用说明.md`  
**产物落点与退役**：`.cursor/skills/formal-method/references/artifact-ledger.md`  
**阶段门禁评估**：`.cursor/skills/formal-method/references/stage-gate-review.md` · 记录 [`reviews/`](reviews/INDEX.md)

| 文件 | 角色 | 处置 |
|------|------|------|
| [`T-SLHDSA-SHAKE-VEC.yaml`](T-SLHDSA-SHAKE-VEC.yaml) | SLH-DSA-SHAKE · **批哈希向量化**（SIM 优先 · 非交付） | **现行**（Probe · `next=Probe` · 队首 `WOTS-BATCH-SIM` · E1 Bridge 绿 · 2026-10-08） |
| [`T-SLHDSA-SHAKE-128-HOST.yaml`](T-SLHDSA-SHAKE-128-HOST.yaml) | FIPS 205 SLH-DSA-SHAKE-128s/f · Host 冷启动（非交付） | **Stop**（Host→history · 2026-10-08） |
| [`T-MLDSA-CUBE-87-INCUBATING.yaml`](T-MLDSA-CUBE-87-INCUBATING.yaml) | ML-DSA-87 cube incubating Write | **Write-prep**（`permit=GRANTED` · customspec×3 · 未写码 · 2026-10-05） |
| [`T-MLDSA-CUBE-65-INCUBATING.yaml`](T-MLDSA-CUBE-65-INCUBATING.yaml) | ML-DSA-65 cube incubating Write | **Write-prep**（同上） |
| [`T-MLDSA-CUBE-44-INCUBATING.yaml`](T-MLDSA-CUBE-44-INCUBATING.yaml) | ML-DSA-44 cube incubating Write | **Write-prep**（同上） |
| [`T-MLDSA-CUBE-VERIFY-WAVE.yaml`](T-MLDSA-CUBE-VERIFY-WAVE.yaml) | ML-DSA Verify_internal · cube-ntt（44→65→87） | **Stop**（accept+reject CPU+SIM 全绿 2026-10-05；探针波） |
| [`T-MLDSA-CUBE-SIGN-WAVE.yaml`](T-MLDSA-CUBE-SIGN-WAVE.yaml) | ML-DSA Sign_internal · cube-ntt（44→65→87） | **Stop**（CPU+SIM ACVP 全绿；拒采跳墙 REJECT；Reviewer PASS 2026-10-05 补档） |
| [`T-MLDSA-CUBE-KEYGEN-WAVE.yaml`](T-MLDSA-CUBE-KEYGEN-WAVE.yaml) | ML-DSA KeyGen · **cube-ntt** · KEM 式 1 MIX=1 用例 · 波内 44→65→87 | **Stop**（KeyGen 波齐 · Probe 65/87 PASS 2026-10-03） |
| [`T-MLDSA-44-VERIFY.yaml`](T-MLDSA-44-VERIFY.yaml) | ML-DSA-44 Verify_internal · aiv-ntt（γ 双叉） | **Stop**（Host×15 + Device SIM accept **2102017** / reject **2320635**） |
| [`T-MLDSA-44-SIGN.yaml`](T-MLDSA-44-SIGN.yaml) | ML-DSA-44 Sign_internal · aiv-ntt（γ 双叉） | **Stop**（Host×30 + Device SIM **6732003**） |

| [`T-MLDSA-65-VERIFY.yaml`](T-MLDSA-65-VERIFY.yaml) | ML-DSA-65 Verify 探针收束 | **Stop**（Host tg10×15 + Device SIM accept **3433926**） |
| [`T-MLDSA-65-SIGN.yaml`](T-MLDSA-65-SIGN.yaml) | ML-DSA-65 Sign 探针收束 | **Stop**（Host×30 + Device SIM tick 4465110） |
| [`T-MLDSA-65-KEYGEN.yaml`](T-MLDSA-65-KEYGEN.yaml) | ML-DSA-65 KeyGen 探针收束（η=4） | **Stop**（Host×25 + Device SIM tick 2761251） |
| [`T-MLDSA-44-KEYGEN.yaml`](T-MLDSA-44-KEYGEN.yaml) | ML-DSA-44 KeyGen 探针收束 | **Stop**（Host+Device SIM tick 1577075） |
| [`T-MLDSA-87-VERIFY.yaml`](T-MLDSA-87-VERIFY.yaml) | ML-DSA-87 Verify 收束 | **Stop**（审计） |
| [`T-MLDSA-87-SIGN.yaml`](T-MLDSA-87-SIGN.yaml) | Sign_internal 收束 | 审计保留；`next=Stop` |
| [`T-MLDSA-87-KEYGEN.yaml`](T-MLDSA-87-KEYGEN.yaml) | KeyGen Host/设备收束 | 审计保留；`next=Stop` |
| [`T-MLDSA-V0.yaml`](T-MLDSA-V0.yaml) | **旧壳**（三算子 v0） | 保留审计；非现行；勿删 |

Γ 源：[`../capability-graph/graph.yaml`](../capability-graph/graph.yaml)。  
约定：**同时只允许一份「现行」CT**。  
多参数组规矩：[`../../notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](../../notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)。

