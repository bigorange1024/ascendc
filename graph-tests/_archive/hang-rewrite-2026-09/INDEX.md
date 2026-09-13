# hang-rewrite-2026-09 — 冻结知识库存（已甄别）

> **原名**：仓库根 `graph_tests/`（下划线）。  
> **现行试验场**：仅 [`graph-tests/`](../../INDEX.md)（连字符）· 交付线 = **cann-ntt EN16/EP07** + **AIV AE-E/AE-P**。  
> **本目录角色**：与现行交付**正交**的旧 Encrypt hang 探索线 → **只读冻结**；禁止续写代码/工单。

## 甄别结论（2026-09-13）

| 类别 | 处置 | 说明 |
|------|------|------|
| 章程 / 计划 / GAP / 空 TRACE 笔记 | **保留·冻结** | 禁令与失败画像仍可对照现行线 |
| `_outbox/` FEEDBACK | **保留·冻结** | 刀次结论；收官摘要另见 research |
| `toys/` E01–E20 探针码 | **已删除** | 与 cann-ntt/AIV 双版本无关；勿再跑 |
| `npu_suite/` | **已删除** | 旧上机包装；现行上机走 `enc_cann_ntt`/`scripts` |
| `_inbox/` 工单 | **已删除** | 已完成纸面；结论在 `_outbox` / research |
| `enc_related/` | **已删除** | 空/旁路索引，无现行价值 |

根目录弃用桩 `graph_tests/`：**已整目录删除**（不再留 README）。

## 保留清单

| 文件/目录 | 用途 |
|-----------|------|
| [`CHARTER.md`](CHARTER.md) | 旧线总章程 / 硬自检 |
| [`SUBAGENT_RULES.md`](SUBAGENT_RULES.md) | 单工时限纪律（历史） |
| [`ENCRYPT_REWRITE_PLAN.md`](ENCRYPT_REWRITE_PLAN.md) | hang 重写计划 |
| [`ENCRYPT_CLEAN_REWRITE.md`](ENCRYPT_CLEAN_REWRITE.md) | clean 加法线（冻结） |
| [`ENCRYPT_GAP.md`](ENCRYPT_GAP.md) | 结构差 G1–G8 |
| [`EARLY_EMPTY_TRACE.md`](EARLY_EMPTY_TRACE.md) | 空 TRACE 收窄 |
| [`DECRYPT_HANG_PLAN.md`](DECRYPT_HANG_PLAN.md) | Decrypt hang（旁路） |
| [`DECRYPT_K131_PLAN.md`](DECRYPT_K131_PLAN.md) | Decaps K（旁路） |
| [`_outbox/`](_outbox/) | FEEDBACK / FB-TASK 冻结结论 |

## 权威迁址（查证据优先这里）

| 主题 | 路径 |
|------|------|
| 现行双版本交付 | [`graph-tests/INDEX.md`](../../INDEX.md) · `enc_cann_ntt/` · `aiv-kem-vector-sim/` |
| hang 探索收官包 | [`docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/`](../../../docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/) |
| 实机无卡死 KB | [`docs/notes/Encrypt-实机无卡死-知识库.md`](../../../docs/notes/Encrypt-实机无卡死-知识库.md) |
| 现行 MIX 反卡死总结 | [`docs/notes/MIX-Encrypt-Encaps-反卡死拓扑技术总结.md`](../../../docs/notes/MIX-Encrypt-Encaps-反卡死拓扑技术总结.md) |

## 旧图谱（只读）

`docs/rg-encrypt-npu-hangfree.yaml` · `docs/rg-kem-encrypt-hang.yaml` · `docs/rg-kem-decrypt-hang.yaml` · `docs/rg-kem-decrypt-k131.yaml`  
（evidence 若仍写已删 `toys/` 路径 → 以收官包 / `_outbox` 为准。）
