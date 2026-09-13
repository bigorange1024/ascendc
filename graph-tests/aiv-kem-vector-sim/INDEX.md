# aiv-kem-vector-sim — 单 AIV · 全向量 · Encrypt/Encaps（SIM）

> **状态（2026-09-13）**：**★固定版本 · AIV NTT 线**  
> 与 cann-ntt **EN16/EP07** 并列的第二条 Encrypt/Encaps 产品线（互不抄核）。  
> - **AE-E PASS**：纯 `ek|m|r`+LUT；DEVICE CBD+SampleNTT+ByteDecode+Encrypt；`c`≡liboqs（SIM tick≈**1885458**）  
> - **AE-P PASS**：纯 `ek|m`+LUT；DEVICE FO+CBD+SampleNTT+ByteDecode+Encrypt；`c/K`≡liboqs（SIM tick≈**1977711**）  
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
| 双版本总览 | [AGENT_HANDOFF.md](../../AGENT_HANDOFF.md) |

与 `enc_cann_ntt`（Cube/MIX 1-launch EN16/EP07）**正交**。

**架构收益**：单 AIV 串多例无需组件同步；N 个 AIV → N 路用例并行。

## Nested foundation

- [`aiv_ntt/`](aiv_ntt/) — AIV NTT/INTT vector-sim foundation (host+NPU)
