# ML-DSA · cube-ntt · KEM 式驻留与实验战役

**状态**：W1 **完成**（CUBE-INTT PASS）；W2 KeyGen **Stop**（2026-10-03 · Reviewer PASS）；W3 Sign **Stop**（2026-10-05 · Reviewer PASS 补档）；W4 Verify **Stop**（2026-10-05 · Reviewer PASS）  
**用户钉死**：

1. 驻留模型对齐 **ML-KEM cube**：**1 MIX / 1 AI Core ≈ 1 用例**（不做双 AIV 主人共享 Cube）。  
2. 实验顺序按 **算子** 而非参数组：`KeyGen(44→65→87) → Sign(44→65→87) → Verify(44→65→87)`。  
3. 算子资产「基本现成」= aiv-ntt 三算子 + `C-DSA-CUBE-NTT` 探针 + KEM cube 壳可参照；**须先分析实现过程再写 cube 业务核**。  
4. 自动实验 + **Methodology Reviewer** subagent 验收；**禁止**擅自分叉 / commit / push。  
5. cube 路线 **禁止**再依赖 `aiv-ntt` 引擎（含 Gather fwd/intt）做生产路径。

**对照**：

- 否决案：双用例共享 Cube（SIM ½ 门仅在 B≥~8 成立，Sign 难凑批）— 见 `/opt/cursor/artifacts/dsa_ntt_aiv_vs_cube/SUMMARY.md`  
- KEM 驻留：[`ML-KEM-满卡多实例吞吐模型.md`](ML-KEM-满卡多实例吞吐模型.md)  
- aiv 多参数组规矩（本战役 **算子序** 覆盖其「一参数组一刀」队列形态）：[`F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)

---

## 0. 驻留与吞吐（锁死）

| 项 | 取值 |
|----|------|
| 内核类型 | `KERNEL_TYPE_MIX_AIC_1_2` |
| 用例绑定 | **每 AIC / 每 MIX = 1 份** KeyGen 或 Sign 或 Verify |
| 满卡例数 | ≈ AIC 数（910B 档常 ≤20），**不是** AIV=40 |
| Cube 角色 | 加速 **本例内部** 的 NTT/INTT 批（合并调用喂满 tile=16） |
| 禁用 | 两 AIV 各绑一例抢共享 AIC；生产路径 `#include` / 链 aiv-ntt |

---

## 1. 战役波次（自动推进，不等用户逐步点头）

| 波 | 内容 | 完成判据（Reviewer G1–G8） |
|----|------|---------------------------|
| **W0 Expand** | 本篇 + KeyGen 实现过程分析 + CT + Missing | 文档齐；`PermitCode` 仍 DENIED |
| **W1 KeyGen 原语** | `C-DSA-CUBE-INTT`（及必要 matvec/批 API）探针 CPU+SIM | 正向/逆向与 golden 模 q；禁 aiv-ntt |
| **W2 KeyGen 业务** | 44 → 65 → 87 各一刀：参数影响 → Probe →（许可后）incubating `exp-…-cube-ntt-*` | 每参数组 CPU liboqs RT；SIM 抽检 |
| **W3 Sign 波** | 同上序 44→65→87 | 另开 CT；含拒采 |
| **W4 Verify 波** | 同上 | accept+reject |
| **W5 收束** | INDEX/STATUS/门禁；**等用户授权再 commit/push** | 工作树意图明确 |

**现行焦点**：**W5 incubating Write-prep**（用户 2026-10-05 升 Γ；CT `T-MLDSA-CUBE-{44,65,87}-INCUBATING` · customspec×9 · **未写码**；禁自行 push）。  
W4 Verify 波已 Stop（44/65/87 CPU+SIM ACVP accept+reject）；cube-ntt 算子序 KeyGen→Sign→Verify **战役探针收口**。  
`examples/` 仍 DENIED；升 Γ retrospective 待用户确认（话术见 `PENDING_CERT.md` · 2026-10-05 cube 批次）；**NPU 真机对照待 ≥2026-10-08**（国庆远程下电）。  
SIM tick 对照：[`F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md`](F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md)。  
真机矩阵计划：[`F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md`](F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md) · 干跑 `bash scripts/cannlab/dsa_cube_npu_matrix_dryrun.sh`。  
Verify 教训：[`F204-ML-DSA-cube-Verify-工程教训.md`](F204-ML-DSA-cube-Verify-工程教训.md)。

---

## 2. KeyGen 为何卡在 INTT（硬事实）

aiv KeyGen（三参数组同构）设备路径：

- `NttPoly`：`ŝ1 ← NTT(s1)` 等  
- `InttPoly` / `InttPolyPreReduce32`：`t ← INTT(Â◦ŝ1)` 后处理  

`C-DSA-CUBE-NTT`（`probe-f204-cube-ntt-author`）目前验收的是 **正向** DSA BAT。  
`gen_pqc_data.py` 虽枚举 `intt`，**核源码无 INTT 路径** → 能力 **`C-DSA-CUBE-INTT` 未就绪**。  
在「禁用 aiv-ntt」约束下，**无 Cube-INTT 就不能做合法 cube KeyGen 生产路径**。

---

## 3. 自动实验编排（Agent / subagent）

| id | 实验 | 执行者 | 产物 |
|----|------|--------|------|
| E0a | 复测 cube fwd NTT（已有） | 主控 / shell | artifacts 摘要 |
| E0b | 尝试 `PQC_OPERATION=intt` 于现探针 | 主控 | **预期 FAIL/未接线** → 写入 Missing |
| E0c | aiv Gather-INTT 基线 tick（对照，不进 cube 生产） | 主控 | 仅对照表 |
| E1 | KeyGen 实现过程：NTT/INTT 调用点与每阶段 poly 数（44/65/87） | explore subagent | [`F204-ML-DSA-cube-KeyGen-实现过程分析.md`](F204-ML-DSA-cube-KeyGen-实现过程分析.md) |
| E2 | KEM cube KeyGen MIX 壳可复用面 | explore subagent | 同上 §KEM |
| E3 | Expand Reviewer | Methodology Reviewer Task | `docs/specs/closure-tables/reviews/` |
| E4+ | W1 Cube-INTT 探针设计与实现 | 后续（Permit 前仅 `ascendc-tests/`） | probe 目录 |

调度原则：W0/W1 内可并行只读分析；**写码串行**；每阶段结束 Reviewer；失败回 Dirty 不跳波。

---

## 4. Git

**无用户明示「提交/推送」→ 禁止 branch / commit / push / PR。**  
本战役所有文档与探针改动先落工作树，汇报等待授权。

---

## 5. 与「一算子一刀」的关系

多参数组 aiv 规矩是「一张 CT 一个参数组算子」。本战役按用户当次指令改为 **算子波 × 波内参数组串行**：

- 同时只有 **一张现行 CT**（现：`T-MLDSA-CUBE-KEYGEN-WAVE` 管 W0–W2 门禁；波内 44/65/87 为子序，不并行焦点）。  
- 禁止同时开 Sign CT。  
- 禁 87 改常量硬套 44/65（影响分析仍强制）。
