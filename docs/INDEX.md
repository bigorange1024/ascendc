# docs — 项目文档索引

**本 INDEX**：本项目撰写文档的入口；讨论见 `qa/INDEX.md`；算子语义见 `examples/INDEX.md`。

---

## 子目录

| 子目录 | INDEX | 用途 |
|--------|-------|------|
| [research/](research/INDEX.md) | **调研草稿**（未定稿；可废弃） |
| [specs/](specs/INDEX.md) | 研究计划、baseline-registry、实施说明 |
| [engineering/](engineering/INDEX.md) | 环境复现、工具链、Agent 清单 |
| [notes/](notes/INDEX.md) | **定稿技术总结**（原理层） |
| [reports/](reports/INDEX.md) | 汇报、论文、正式报告（含 [方法论精髓简报](reports/Agent预研形式方法-方法论精髓与效果-简报.pdf)） |
| [history/](history/INDEX.md) | **归档**：旧推理图谱 / cannbot·hang 叙事笔记 |

> **`research/` 与 `notes/`**：草稿 → research；结论稳定后再按 [技术总结写作模板](notes/技术总结写作模板.md) 写入 notes。  
> 历史：2026-06-18 曾整目录迁入 notes；**2026-07-15** 恢复 research 作调研区。

---

## 快速入口

| 场景 | 阅读 |
|------|------|
| **Encrypt × cann-ntt（当前主线）** | KB/能力/工作模式见 [`notes/Encrypt-cann-ntt-kb.md`](notes/Encrypt-cann-ntt-kb.md)；DAG [`rg-encrypt-cann-ntt.yaml`](rg-encrypt-cann-ntt.yaml)；场 [`graph-tests/enc_cann_ntt/`](../graph-tests/enc_cann_ntt/) |
| **Encrypt hang 重写（已归档）** | [`notes/Encrypt-hang-rewrite-kb.md`](history/notes/Encrypt-hang-rewrite-kb.md) · [`rg-encrypt-hang-rewrite.yaml`](history/rg/rg-encrypt-hang-rewrite.yaml) |
| **Encrypt/l18 卡死推理图谱（已归档）** | [`rg-encrypt-l18.yaml`](history/rg/rg-encrypt-l18.yaml)（工具：`thirdparty/reasoning-graph-skill/`） |
| **Decrypt fused 卡死推理图谱（已归档）** | [`rg-decrypt-fused.yaml`](history/rg/rg-decrypt-fused.yaml)（试验场 [`graph-tests/history/decrypt-softsync-toy/`](../graph-tests/history/decrypt-softsync-toy/INDEX.md)） |
| 新 Agent / 新机器 | [engineering/环境复现与开发指南.md](engineering/环境复现与开发指南.md) §12–§14；探针超时见 [engineering/内核计算超时与性能定标.md](engineering/内核计算超时与性能定标.md)；额度排程见 [engineering/Cloud-Agent额度与验收分层.md](engineering/Cloud-Agent额度与验收分层.md) |
| **写调研草稿** | [research/INDEX.md](research/INDEX.md) |
| **ML-KEM-512（有条件完成至 incubating）** | [specs/fips203-mlkem512-parameter-card.md](specs/fips203-mlkem512-parameter-card.md) · [P1 表](specs/fips203-mlkem512-p1-gap-and-cases.md) · [计划](research/MLKEM-512-从0到exp完整实现计划.md) · [当日纪要](../qa/2026-07/2026-07-27-768收尾复盘与文档刷新.md) |
| **ML-KEM-768（有条件完成至 incubating）** | [specs/fips203-mlkem768-parameter-card.md](specs/fips203-mlkem768-parameter-card.md) · [P1 用例表](specs/fips203-mlkem768-p1-gap-and-cases.md) · [计划](research/MLKEM-768-从0到exp完整实现计划.md) · [教材第8章](research/从已验证能力到合法派生-面向Agent预研的形式方法教材草案.pdf) · [当日纪要](../qa/2026-07/2026-07-27-768收尾复盘与文档刷新.md) |
| **写技术总结** | [notes/技术总结写作模板.md](notes/技术总结写作模板.md)；归档约定见 [ascendc-development.mdc](../.cursor/rules/ascendc-development.mdc) |
| **Encrypt cannbot 重建（已归档）** | [反卡死拓扑总结（暂行）](notes/MIX-Encrypt-Encaps-反卡死拓扑技术总结.md) · [work-mode](history/notes/Encrypt-cannbot-rebuild-work-mode.md) · [KB](history/notes/Encrypt-cannbot-rebuild-kb.md) · [积木清单](history/notes/Encrypt-cannbot-rebuild-capability-inventory.md) · [DAG](history/rg/rg-encrypt-cannbot-rebuild.yaml) · [graph-tests](../graph-tests/INDEX.md) |
| **frozen 治理** | [notes/研究路线与frozen治理.md](notes/研究路线与frozen治理.md) |
| **ML-KEM NTT** | [notes/MLKEM-NTT-实现总结.md](notes/MLKEM-NTT-实现总结.md) + [向量与标量指南](notes/MLKEM-NTT-向量与标量实现指南.md) |
| **NTT+内积融合** | [notes/F203-2s1e-NTT内积UB融合技术总结.md](notes/F203-2s1e-NTT内积UB融合技术总结.md) |
| **内积 4×4×1** | [notes/F203-innerproduct-k4-技术总结.md](notes/F203-innerproduct-k4-技术总结.md) |
| merged_kyber MIX（frozen） | [notes/F203-merged-kyber-MIX路线技术总结.md](notes/F203-merged-kyber-MIX路线技术总结.md) |
| NTT 内 Matmul 废弃 | [notes/NTT-Matmul路线废弃说明.md](notes/NTT-Matmul路线废弃说明.md) |
| DataCopy / TQue | [notes/ascendc-DataCopy与数据搬运知识库.md](notes/ascendc-DataCopy与数据搬运知识库.md)、[TQue 知识库](notes/ascendc-TQue与Pipe框架知识库.md) |
| 多核 MatMul tiling | [notes/AscendC-多核MatMul-tiling技术总结.md](notes/AscendC-多核MatMul-tiling技术总结.md) |
| **Encrypt 实机无卡死（旧探索·已归档）** | 知识库 [Encrypt-实机无卡死-知识库.md](notes/Encrypt-实机无卡死-知识库.md) · 图谱 [rg-encrypt-npu-hangfree.yaml](history/rg/rg-encrypt-npu-hangfree.yaml) · [HTML](history/rg/rg-encrypt-npu-hangfree.html) · 计划 [`docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/INDEX.md`](../docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/INDEX.md) |
| **Encrypt 卡死推理图谱（已归档）** | [rg-kem-encrypt-hang.yaml](history/rg/rg-kem-encrypt-hang.yaml) · [viewer HTML](history/rg/rg-kem-encrypt-hang.html) · [主控↔subagent 协议](history/rg-protocol/AGENT_TASK_PROTOCOL.md) · 归档实验区 [`docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/`](../docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/INDEX.md) · **现行** [`graph-tests/`](../graph-tests/INDEX.md) |
| **Decrypt 卡死推理图谱（已归档）** | [rg-kem-decrypt-hang.yaml](history/rg/rg-kem-decrypt-hang.yaml) · [viewer HTML](history/rg/rg-kem-decrypt-hang.html) · 计划 [`docs/history/rg/rg-kem-decrypt-hang.yaml`](../docs/history/rg/rg-kem-decrypt-hang.yaml) |
| **Decaps K 错推理图谱（已归档）** | [rg-kem-decrypt-k131.yaml](history/rg/rg-kem-decrypt-k131.yaml) · [viewer HTML](history/rg/rg-kem-decrypt-k131.html) |
| **干净重写 Encrypt 设计** | [`docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/INDEX.md`](../docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/INDEX.md) |

---

## 维护

增删 `docs/` 文档 → 更新对应子目录 `INDEX.md` 与本表。
