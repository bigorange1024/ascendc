# aiv-kem-vector-sim — 单 AIV · 全向量 · Encrypt/Encaps/KeyGen/Decrypt/Decaps（SIM）

> **状态（2026-09-14）**：**★FIXED · AIV NTT 线**（Encrypt/Encaps/KeyGen/Decrypt/Decaps；cpu+SIM+**NPU×30 hang=0**）  
> 与 cann-ntt **EN16/EP07**（及 KG16/KK07/DN16/DP07）并列的第二条产品线（互不抄核）。  
> - **AE-E FIXED**：纯 `ek|m|r`+LUT；DEVICE CBD+SampleNTT+ByteDecode+Encrypt；`c`≡liboqs；NPU ΣTD=**1198.180 µs**  
> - **AE-P FIXED**：纯 `ek|m`+LUT；DEVICE FO+CBD+SampleNTT+ByteDecode+Encrypt；`c/K`≡liboqs；NPU ΣTD=**1252.860 µs**  
> - **AK-G FIXED**：`d`+LUT → `ek_pke|dk_pke`（Alg.13）；NPU ΣTD=**782.560 µs**  
> - **AK-K FIXED**：`d|z`+LUT → `ek_kem|dk_kem`（Alg.16）；NPU ΣTD=**840.940 µs**  
> - **AD-D FIXED**：`dk_pke|c`+LUT → `m`（Alg.15）；NPU ΣTD=**320.340 µs**  
> - **AD-P FIXED**：`dk_kem|c`+LUT → `K`（Alg.18）；NPU ΣTD=**1626.320 µs**  
> - Host launch=**1**；禁 Cube / CrossCore / GATE 胖 MIX  
> - NPU 纪要：[`qa/2026-09/2026-09-14-ops12-npu30-task-duration.md`](../../qa/2026-09/2026-09-14-ops12-npu30-task-duration.md)

| 文档 | 路径 |
|------|------|
| 资产清单 | [ASSETS.md](ASSETS.md) |
| PLAN / QUEUE | [PLAN](../history/campaigns/aiv-kem-vector-sim-PLAN.md) · [QUEUE](../history/campaigns/aiv-kem-vector-sim-QUEUE.md)（已归档） |
| 任务书 | [tasks](../history/campaigns/aiv-kem-vector-sim-tasks/)（已归档） |
| KB | [Encrypt-aiv-vector-kb.md](../../docs/notes/Encrypt-aiv-vector-kb.md) |
| 图谱 | [rg-encrypt-aiv-vector.yaml](../../docs/rg-encrypt-aiv-vector.yaml) |
| Encrypt | [AE-E-encrypt/STATUS.md](AE-E-encrypt/STATUS.md) |
| Encaps | [AE-P-encaps/STATUS.md](AE-P-encaps/STATUS.md) |
| PKE KeyGen | [AK-G-pke-keygen/STATUS.md](AK-G-pke-keygen/STATUS.md) |
| KEM KeyGen | [AK-K-kem-keygen/STATUS.md](AK-K-kem-keygen/STATUS.md) |
| Decrypt | [AD-D-decrypt/STATUS.md](AD-D-decrypt/STATUS.md) |
| Decaps | [AD-P-decaps/STATUS.md](AD-P-decaps/STATUS.md) |
| 过夜战役 | [../history/campaigns/CAMPAIGN-kg-dec-1launch-overnight.md](../history/campaigns/CAMPAIGN-kg-dec-1launch-overnight.md) |
| 双版本总览 | [AGENT_HANDOFF.md](../../AGENT_HANDOFF.md) |

与 `enc_cann_ntt` / `kg_cann_ntt` / `dec_cann_ntt`（Cube/MIX 1-launch）**正交**。

**架构收益**：单 AIV 串多例无需组件同步；N 个 AIV → N 路用例并行。

## Nested foundation

- AIV NTT 积木 **AV01** 已迁 [`../history/aiv_ntt/`](../history/aiv_ntt/INDEX.md)（表已 vendor 进各 FIXED 算子的 `generated/`；不再作编译依赖）。
