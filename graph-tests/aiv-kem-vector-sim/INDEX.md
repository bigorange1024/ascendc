# aiv-kem-vector-sim — 单 AIV · 全向量 · Encrypt/Encaps/KeyGen/Decrypt/Decaps（SIM）

> **状态（2026-09-13）**：**★FIXED · AIV NTT 线**（Encrypt/Encaps/KeyGen/Decrypt/Decaps；cpu+SIM）  
> 与 cann-ntt **EN16/EP07**（及 KG16/KK07/DN16/DP07）并列的第二条产品线（互不抄核）。  
> - **AE-E FIXED**：纯 `ek|m|r`+LUT；DEVICE CBD+SampleNTT+ByteDecode+Encrypt；`c`≡liboqs  
> - **AE-P FIXED**：纯 `ek|m`+LUT；DEVICE FO+CBD+SampleNTT+ByteDecode+Encrypt；`c/K`≡liboqs  
> - **AK-G FIXED**：`d`+LUT → `ek_pke|dk_pke`（Alg.13）；cpu+SIM ≡liboqs；tick=1276261  
> - **AK-K FIXED**：`d|z`+LUT → `ek_kem|dk_kem`（Alg.19）；cpu+SIM ≡liboqs；tick=1358318  
> - **AD-D FIXED**：`dk_pke|c`+LUT → `m`（Alg.15）；cpu+SIM ≡liboqs；tick=456623  
> - **AD-P FIXED**：`dk_kem|c`+LUT → `K`（Alg.21）；cpu+SIM ≡liboqs；tick=2511344 · wall≈519s  
> - Host launch=**1**；禁 Cube / CrossCore / GATE 胖 MIX  
> - NPU：未上（另授权）

| 文档 | 路径 |
|------|------|
| 资产清单 | [ASSETS.md](ASSETS.md) |
| PLAN / QUEUE | [PLAN.md](PLAN.md) · [QUEUE.md](QUEUE.md) |
| 任务书 | [tasks/TASK-AE-FULL-ASCENDC.md](tasks/TASK-AE-FULL-ASCENDC.md) |
| KB | [Encrypt-aiv-vector-kb.md](../../docs/notes/Encrypt-aiv-vector-kb.md) |
| 图谱 | [rg-encrypt-aiv-vector.yaml](../../docs/rg-encrypt-aiv-vector.yaml) |
| Encrypt | [AE-E-encrypt/STATUS.md](AE-E-encrypt/STATUS.md) |
| Encaps | [AE-P-encaps/STATUS.md](AE-P-encaps/STATUS.md) |
| PKE KeyGen | [AK-G-pke-keygen/STATUS.md](AK-G-pke-keygen/STATUS.md) |
| KEM KeyGen | [AK-K-kem-keygen/STATUS.md](AK-K-kem-keygen/STATUS.md) |
| Decrypt | [AD-D-decrypt/STATUS.md](AD-D-decrypt/STATUS.md) |
| Decaps | [AD-P-decaps/STATUS.md](AD-P-decaps/STATUS.md) |
| 过夜战役 | [../CAMPAIGN-kg-dec-1launch-overnight.md](../CAMPAIGN-kg-dec-1launch-overnight.md) |
| 双版本总览 | [AGENT_HANDOFF.md](../../AGENT_HANDOFF.md) |

与 `enc_cann_ntt` / `kg_cann_ntt` / `dec_cann_ntt`（Cube/MIX 1-launch）**正交**。

**架构收益**：单 AIV 串多例无需组件同步；N 个 AIV → N 路用例并行。

## Nested foundation

- [`aiv_ntt/`](aiv_ntt/) — AIV NTT/INTT vector-sim foundation (host+NPU)
