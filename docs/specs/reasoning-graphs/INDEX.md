# reasoning-graphs — 算子×平台优化技术推理图谱

> **2026-11-07**：按「每个算子一张图、910/950 分开」重绘。重心是**优化实现技术**与 **Q→F→J→D 推理链**；少放纯实验结果点。> **2026-11-12**：ML-DSA 单用例 **AIV 主 / Cube 对照**（设备 ExpandA 后）写入 DSA 共享节点。> 共享工程反卡死机制仍见 [`docs/rg-ascendc-engineering.yaml`](../../rg-ascendc-engineering.yaml)。> 校验：`python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml <file>` · 可视化：`python3 scripts/rg_viz.py --yaml <file> --out <file.viz.html>`。

## 设计原则

1. **一算子一图**：ML-KEM Ops12 六算子、ML-DSA 三算子、SLH-DSA 三算子。
2. **平台分叉**：`*-910.yaml` / `*-950.yaml`；950 内再分 `stable-port`（无 RegTensor⇒单核≈910）与 `batch-vf`（RegTensor）。
3. **技术进图、数字少进图**：ΣTD/ops 表留在 `qa/` 与 PERF；图上只保留支撑技术结论所必需的薄测量事实。
4. **生成器**：[`scripts/rg_generators/gen_opt_tech_rgs.py`](../../../scripts/rg_generators/gen_opt_tech_rgs.py)（可重跑；手改请回写生成器）。

## 目录

| 算子 | 910 | 950 |
|------|-----|-----|
| ML-KEM PKE KeyGen | [rg-mlkem-pke-keygen-910](rg-mlkem-pke-keygen-910.yaml) | [rg-mlkem-pke-keygen-950](rg-mlkem-pke-keygen-950.yaml) |
| ML-KEM PKE Encrypt | [rg-mlkem-pke-encrypt-910](rg-mlkem-pke-encrypt-910.yaml) | [rg-mlkem-pke-encrypt-950](rg-mlkem-pke-encrypt-950.yaml) |
| ML-KEM PKE Decrypt | [rg-mlkem-pke-decrypt-910](rg-mlkem-pke-decrypt-910.yaml) | [rg-mlkem-pke-decrypt-950](rg-mlkem-pke-decrypt-950.yaml) |
| ML-KEM KEM KeyGen | [rg-mlkem-kem-keygen-910](rg-mlkem-kem-keygen-910.yaml) | [rg-mlkem-kem-keygen-950](rg-mlkem-kem-keygen-950.yaml) |
| ML-KEM KEM Encaps | [rg-mlkem-kem-encaps-910](rg-mlkem-kem-encaps-910.yaml) | [rg-mlkem-kem-encaps-950](rg-mlkem-kem-encaps-950.yaml) |
| ML-KEM KEM Decaps | [rg-mlkem-kem-decaps-910](rg-mlkem-kem-decaps-910.yaml) | [rg-mlkem-kem-decaps-950](rg-mlkem-kem-decaps-950.yaml) |
| ML-DSA KeyGen | [rg-mldsa-keygen-910](rg-mldsa-keygen-910.yaml) | [rg-mldsa-keygen-950](rg-mldsa-keygen-950.yaml) |
| ML-DSA Sign | [rg-mldsa-sign-910](rg-mldsa-sign-910.yaml) | [rg-mldsa-sign-950](rg-mldsa-sign-950.yaml) |
| ML-DSA Verify | [rg-mldsa-verify-910](rg-mldsa-verify-910.yaml) | [rg-mldsa-verify-950](rg-mldsa-verify-950.yaml) |
| SLH-DSA KeyGen | [rg-slhdsa-keygen-910](rg-slhdsa-keygen-910.yaml) | [rg-slhdsa-keygen-950](rg-slhdsa-keygen-950.yaml) |
| SLH-DSA Sign | [rg-slhdsa-sign-910](rg-slhdsa-sign-910.yaml) | [rg-slhdsa-sign-950](rg-slhdsa-sign-950.yaml) |
| SLH-DSA Verify | [rg-slhdsa-verify-910](rg-slhdsa-verify-910.yaml) | [rg-slhdsa-verify-950](rg-slhdsa-verify-950.yaml) |

## 专题推理（跨算子）

| 图 | 说明 |
|----|------|
| [rg-950-regtensor-single-op](rg-950-regtensor-single-op.yaml) · [viz](rg-950-regtensor-single-op.viz.html) | **单用例 MI=1 加速推理**：Encaps-768 例子；B/R/H 多路线；缓 Tag5T 整换 |
| 实验列表 · 过程 · KB | [`…实验列表.md`](../../notes/rg-950-regtensor-single-op-实验列表.md) · [`…实验过程设计.md`](../../notes/rg-950-regtensor-single-op-实验过程设计.md) · [`…-kb.md`](../../notes/rg-950-regtensor-single-op-kb.md)（每刀刷新 KB+本图） |
| [rg-950-cube-multicore-plan](rg-950-cube-multicore-plan.yaml) | **Cube MI=1 + 多核** 后续计划骨架 |
| Cube/多核实验计划 | [`rg-950-cube-multicore-实验计划.md`](../../notes/rg-950-cube-multicore-实验计划.md) |

## 平台优化知识库（RG 之上的推理主链）

算子图展开的是底层技术点；平台级「继承 / 分叉 / 单核下一刀」见：

- [`docs/specs/opt-knowledge/INDEX.md`](../opt-knowledge/INDEX.md)
- [`docs/notes/kb-pqc-opt-910B3.md`](../../notes/kb-pqc-opt-910B3.md)
- [`docs/notes/kb-pqc-opt-950PR.md`](../../notes/kb-pqc-opt-950PR.md)

**ML-DSA 单用例选型（2026-11-12）**：主看 AIV（MI=1）→ shard 辅助 → Cube 对照；见 `D-DSA-AIV-FIRST`。

## 与旧 `docs/rg-*.yaml` 关系

| 旧图 | 关系 |
|------|------|
| `docs/rg-ascendc-engineering.yaml` | **仍为**共享工程机制真理源 |
| `docs/rg-encrypt-*.yaml` / `docs/rg-mldsa*.yaml` / `docs/rg-slhdsa*.yaml` | 战役/参数组历史图；**优化技术主线改以本目录为准** |
| `docs/specs/capability-graph/rg-capability-base.yaml` | 能力闭包底座；不替代本目录算子优化图 |
