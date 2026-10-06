# docs/specs/capability-graph — 工程能力图谱

**能力清单台账（W0–W7，非推理）**：[`graph.yaml`](graph.yaml)  
**能力闭包推理图谱**：[`rg-capability-base.yaml`](rg-capability-base.yaml)  
**官方可视化**：[`rg-capability-base.viz.html`](rg-capability-base.viz.html)  
（`scripts/rg_viz.py` + `thirdparty/reasoning-graph-skill`；体例 Q→F→J→D）  
**Schema**：[`SCHEMA.md`](SCHEMA.md)  
**Skill**：[`.cursor/skills/formal-method/SKILL.md`](../../../.cursor/skills/formal-method/SKILL.md)（原 capability-graph + method-math 已合并）  
**产物落点 / 退役**：[`.cursor/skills/formal-method/references/artifact-ledger.md`](../../../.cursor/skills/formal-method/references/artifact-ledger.md)  
**待确认 / 确认记录 Γ**：[`PENDING_CERT.md`](PENDING_CERT.md)

## 拍板

1. 全量覆盖 **W0–W7**。  
2. 单文件 `graph.yaml` 台账。  
3. `certified` = 测试认可 **且须用户确认**。  
4. 可视化必须走官方 `rg_viz`（**仅** `thirdparty/reasoning-graph-skill`；禁止自造出图）。  
5. **2026-09-25** 目录迁入 `docs/specs/capability-graph/`（不再使用顶层 `docs/capability/`）。  
6. **2026-09-29**：formal-method / 自研 Skill **必须配合** `reasoning-graph-skill` + `cannbot-skills`；`check_rg_dag` 废除拓扑 fallback。

## 统计

以 `python3` 加载 `graph.yaml` 做 deps 闭合检查为准（本机可跑 `scripts/cg_validate.py`）。  
RG：`docs/specs/capability-graph/rg-capability-base.yaml`（官方 `rg_viz` 需 `thirdparty/reasoning-graph-skill`）。  
**2026-09-28**：节点约 111；Sign 积木 7 条 candidate；当时 CT=`T-MLDSA-87-SIGN`（现 **Stop**）。  
**2026-09-29**：+`C-DSA-ARITH-VEC`；RG 经 reasoning-graph-skill 校验；`cannbot-skills` 已 clone。  
**2026-09-30**：多参数组 44/65 KeyGen+Sign/Verify + **44-Sign/Verify Stop**（Verify SIM accept **2102017**）；aiv 队列完结 · main。  
**2026-10-05**：cube-ntt 战役 KeyGen+Sign+Verify（44/65/87）**升 Γ**（用户确认）· incubating Write-prep CT×3 · customspec×9；节点约 **147+**。

## 与其它图谱

| 路径 | 角色 |
|------|------|
| 本目录 | 能力台账 + 能力闭包推理视图 |
| [`../../rg-ascendc-engineering.yaml`](../../rg-ascendc-engineering.yaml) | 全工程工程推理 DAG |
| [`../../rg-mldsa-cube-verify.yaml`](../../rg-mldsa-cube-verify.yaml) | cube Verify 战役 RG（**2026-10-05** Stop） |
| [`../../rg-mldsa-cube-sign.yaml`](../../rg-mldsa-cube-sign.yaml) | cube Sign 战役 RG（**2026-10-05** Stop · 对象节点体例） |
| [`../../rg-mldsa-cube-keygen.yaml`](../../rg-mldsa-cube-keygen.yaml) | cube KeyGen 战役 RG（Stop） |
| [`../../rg-mldsa44-verify.yaml`](../../rg-mldsa44-verify.yaml) | 44-Verify 战役 RG（Stop） |
| [`../../rg-mldsa44-sign.yaml`](../../rg-mldsa44-sign.yaml) | 44-Sign 战役 RG（Stop） |
| [`../../rg-mldsa65-verify.yaml`](../../rg-mldsa65-verify.yaml) | 65-Verify 战役 RG（Stop） |
| [`../../rg-mldsa65-sign.yaml`](../../rg-mldsa65-sign.yaml) | 65-Sign 战役 RG（Stop） |
| [`../../rg-mldsa65-keygen.yaml`](../../rg-mldsa65-keygen.yaml) | 65-KeyGen 战役 RG（Stop） |
| [`../../rg-mldsa44-keygen.yaml`](../../rg-mldsa44-keygen.yaml) | 44-KeyGen 战役 RG（Stop） |
| [`../../rg-mldsa87-sign-internal.yaml`](../../rg-mldsa87-sign-internal.yaml) | Sign_internal 战役 RG（**2026-09-29** `D-ARITH-W1` 定调 arith-vec） |
| [`../../rg-slhdsa-shake128-host.yaml`](../../rg-slhdsa-shake128-host.yaml) | SLH-DSA-SHAKE-128s/f Host 冷启动战役 RG（**2026-10-06**） |
| [`../closure-tables/`](../closure-tables/) | 任务闭包表 CT |
