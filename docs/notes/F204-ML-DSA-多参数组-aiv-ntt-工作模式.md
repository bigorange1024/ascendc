# ML-DSA 多参数组 · aiv-ntt · 工作模式（规矩钉死）

**状态**：现行（2026-09-30 用户拍板）  
**范围**：在已交付 **ML-DSA-87** aiv-ntt 三算子之外，按参数组补 **44 / 65** 的 **KeyGen / Sign / Verify** internal。  
**Skill 三联**：`formal-method` + `thirdparty/reasoning-graph-skill` + `thirdparty/cannbot-skills`（缺 RG skill **停工**；缺 cannbot 记 CT `warn`，不得假装已审计）。

---

## 0. 一句话

**一次只做一个算子命题 \(T\)**；先**参数影响分析**再编码；用图谱做有界推理找缺项；实验过程按形式方法自动机推进；每阶段结束必须 **Methodology Reviewer** subagent PASS。

---

## 1. 命题队列（锁序 · 禁并行焦点）

| 序 | CT id | \(T\) | 为何此序 |
|----|-------|-------|----------|
| 1 | `T-MLDSA-44-KEYGEN` | ML-DSA-44 KeyGen_internal · aiv-ntt | **Stop** |
| 2 | `T-MLDSA-65-KEYGEN` | ML-DSA-65 KeyGen_internal | **Stop**（η=4） |
| 3 | `T-MLDSA-65-SIGN` | ML-DSA-65 Sign_internal | **Stop** |
| 4 | `T-MLDSA-65-VERIFY` | ML-DSA-65 Verify_internal | **Stop** |
| 5 | `T-MLDSA-44-SIGN` | ML-DSA-44 Sign_internal | **Stop**（γ 双叉 · SIM 6732003） |
| 6 | `T-MLDSA-44-VERIFY` | ML-DSA-44 Verify_internal | **Stop**（SIM accept 2102017 / reject 2320635） |

**禁止**：一张 CT 塞两个参数组或两个顶层算子；无用户新命题把后序塞进现行 CT；同时推进两张「现行」CT。

---

## 2. Skill / 角色

| 角色 | 做 | 禁止 |
|------|----|------|
| **主控 Agent** | 维护现行 CT / 战役 RG / KB；算 \(M\)；只执行 `a∈Next(CT)`；跑 NPU；阶段结束前派 Reviewer | 自评 PASS；无 CT 写 `examples/`；贪多算子 |
| **Methodology Reviewer**（独立 Task） | 只读审 G1–G8；`rg_validate`；verdict PASS\|FAIL | 继续实现；升 Γ；commit |
| **设计/编码/CPU·SIM subagent** | 在 `fill_whitelist` 内补缺；回 FEEDBACK | 改 CT `next`；SSH/NPU；升 Γ |
| **cannbot** | Probe/Write 设备路径前：`ascendc-sync-audit`；API 拿不准：`ascendc-api-best-practices`；挂死：`ascendc-crash-debug` | 无 thirdparty 时装跑过 |

---

## 3. 自动机（须可陈述为合法运行）

对齐 formal-method [`automaton.md`](../../.cursor/skills/formal-method/references/automaton.md)：

```text
Init → Expand → Probe* → (Certify 批量·retrospective) → Write → Stop
         ↑________ Dirty（证伪/越界）________↓
```

| 状态 | 允许产物 | 禁止 |
|------|----------|------|
| Expand | 参数卡 · 参数影响分析 · CT · 战役 RG · candidate 入库 | `examples/` 内核；宣称「可写码」 |
| Probe | `library/shared` / `ascendc-tests` 队首；`tests_ok`；KB 回写 | 跳队首；Host 绿冒充 Device 顶层 `tests_ok` |
| Certify | PENDING_CERT 话术 | 擅自 `gamma:true` |
| Write | 仅 `PermitCode=GRANTED` ∧ 指定 `*-customspec.*` | 把 87 目录改常量顶替 44/65 |
| Stop | 收束本 \(T\) | 无新命题扩 scope |

**正确性口径（形式语言）**：每次声称「本阶段完成」= 存在一条从 `Init` 到当前状态的合法字，且该字的标签与 CT.`stage_review` / RG 节点 status 一致；Reviewer 检查的是这条字是否被证据支撑，而不是口头叙事。

---

## 4. 参数影响分析（编码前硬门禁）

每个新 \(T\) **Expand 必交**一篇「参数影响与缺项」笔记，至少含：

1. **对照表**：本参数组 vs 已交付参照组（通常 87）的 \((k,\ell),\eta,\tau,\beta,\gamma_1,\gamma_2,\omega,\tilde{c}\) 与 pk/sk/sig 尺寸。  
2. **算子切片**：本 \(T\) **实际用到**哪些符号（KeyGen 不用 γ₁/γ₂/τ/ω）。  
3. **能力分类**：
   - **可复用**：与参数无关的已证积木（如 `q,n` 的 aiv-ntt / `C-DSA-MOD-Q`）。  
   - **须重证**：算法同构但维数/界变化（如 η=2 ExpandS 在 \((k,\ell)=(4,4)\)）。  
   - **须新开**：算法分支不同（η=4；γ₁=2¹⁷；γ₂=/88）。  
4. **禁硬套清单**：点名哪些 87 文件/常量**不得** `s/8/4` 式改参冒充。  
5. **Missing 队**：只含本 \(T\) 的 \(\mathrm{Dep}^*\)；未点名算子不进队。

未交本分析 → **禁止** Probe 写共享库 / 设备核。

---

## 5. 图谱与知识库落点

| 面 | 路径 |
|----|------|
| Γ 台账 | `docs/specs/capability-graph/graph.yaml` |
| 能力闭包 RG | `docs/specs/capability-graph/rg-capability-base.yaml`（积累后 `rg_validate`+`rg_viz`） |
| 战役 RG | `docs/rg-mldsa{44,65}-{keygen,sign,verify}.yaml` |
| CT | `docs/specs/closure-tables/T-MLDSA-{44,65}-*.yaml`（现行唯一） |
| 参数卡 | `docs/specs/fips204-mldsa{44,65,87}-parameter-card.md` |
| KB / 影响分析 | `docs/notes/F204-ML-DSA-*` |
| Reviewer | `docs/specs/closure-tables/reviews/` |

校验（硬）：

```bash
python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml <战役RG>
python3 scripts/rg_viz.py --yaml <战役RG> --out <同名.viz.html>
# 若存在：
python3 scripts/cg_validate.py --yaml docs/specs/capability-graph/graph.yaml
```

---

## 6. MinimalFill 与阶段门禁

- 每轮至多一个 `minimal_fill_head`。  
- `gamma_policy=retrospective`：不每刀催升 Γ；成功收工再追溯；失败不升 cert。  
- **结束 Expand / Probe / … 前**：Task → Methodology Reviewer；**未 PASS 禁止**对用户说本阶段可验收、禁止开下一队首。  
- 跳过仅 `/no-stage-gate`。

---

## 7. 与 87 已交付的关系

- 87 KeyGen/Sign/Verify stable：**只读参照**；evidence 可挂靠**参数无关**积木。  
- **禁止**在 87 目录内改参「临时验证 44」。  
- 44/65 新树：`examples/incubating/ml-dsa/ml-dsa-{44,65}/…`（仅 Write 阶段且 GRANTED 后）；stable 晋级另命题。

---

## 8. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | 初稿：用户要求一算子一刀 + 方法论/RG/cannbot + 参数影响分析 + Reviewer |
