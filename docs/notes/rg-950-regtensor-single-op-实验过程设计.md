# RegTensor 单用例加速 · 实验过程设计

| 项 | 内容 |
|----|------|
| **战役** | `rg-950-regtensor-single-op` |
| **状态** | **例子+列表已定 · 待开 950PR 后从 B00 开刀** |
| **平台** | Ascend950PR · 单 AIV · Encaps-768 aiv-ntt |
| **实验列表** | [`rg-950-regtensor-single-op-实验列表.md`](rg-950-regtensor-single-op-实验列表.md)（**权威：目标%与分支**） |
| **推理图** | [`docs/specs/reasoning-graphs/rg-950-regtensor-single-op.yaml`](../specs/reasoning-graphs/rg-950-regtensor-single-op.yaml) |
| **平台 KB** | [`kb-pqc-opt-950PR.md`](kb-pqc-opt-950PR.md) |
| **战役 KB** | [`rg-950-regtensor-single-op-kb.md`](rg-950-regtensor-single-op-kb.md) |
| **实验导演** | Experimental Director subagent（`bc-1b48aba0-b268-5bf4-82f8-f16eddacb8ad`） |
| **上机执行** | 主控 Agent；步骤经导演认可后再上机 |
| **刷新** | 2026-11-09 · 目标改为 10%；多路线 B/R/H |

---

## 0. 导演决议摘要（默认契约）

| 项 | 默认值 | 理由 |
|----|--------|------|
| **TARGET_E2E_PCT** | **10%** | 用户给定「不高不低」；相对 stable-port 同算子 ΣTD |
| **TARGET_BRICK_PCT** | **20%** | 约 2× e2e，给挂接损耗留余量 |
| **N_MAX** | **8** | 含失败刀；B00/P3 不占刀 |
| **载体** | **Encaps-768 · aiv-ntt · MI=1 · 单 AIV** | ΣTD₀≈835.54 µs（B00 重锁） |
| **入口** | **路线 B · B00→B01** | 先瓶颈再决定是否上 RegTensor（路线 R） |
| **主口径** | MI=1 **ΣTD** | 禁 ops/s、禁满核 56、禁 Host wall 结案 |
| **STOP_SUCCESS** | e2e≥10% ∧ 砖块≥20% ∧ 对拍 PASS ∧ 未破禁令 | 双看 |
| **STOP_EXHAUSTED** | 刀尽或 B/R/H 分支用尽 | **仍刷新** KB/RG |

> 目标%已按用户意见定为 **10%**。开刀条件：950PR 可达；从 **B00** 开始（勿跳过 B 直接 R）。

---

## 1. 总流程（推理 ↔ 实验闭环）

```text
定目标% + 例子 ──► KB（人话精炼）+ RG ──► 实验列表（分支）
                      │
                      ▼
        ┌──► 导演读最新 KB + 图谱 ──► 发 TASK
        │         │
        │         ▼
        │      主控写步骤 → 导演认可 → 上机 → FEEDBACK
        │         │
        │         ▼
        │      刷新战役 KB + RG（失败优先；人话、短）
        │         │
        │         ▼
        │      导演再读最新 KB/RG → CONTINUE / RETARGET / STOP_*
        │         │
        │         ├── STOP_* ──► 再刷一遍 KB/RG/纪要 ──► 收官
        │         └── CONTINUE/RETARGET ──┘
        │
        └── 未刷新 KB/RG：禁止发下一刀
```

**图谱与知识库跟着实验走**，不是开局推完就冻住。每刀后改节点 status/deps，再用新状态排下一路径。

---

## 2. 角色与通信规范

### 2.1 角色

| 角色 | 做 | 不做 |
|------|----|------|
| **实验导演（subagent）** | 读最新 KB/RG；发 `TASK`；收 `FEEDBACK` 后**亲自刷新或审定** KB+图谱；再据此排下一刀 / STOP | 不上机改 NPU（除非委托）；不凭过期 KB 排刀 |
| **主控 Agent** | 写步骤→导演认可→上机→FEEDBACK；可代写 KB/RG 草稿供导演审定 | 不擅自改 TARGET/N_MAX/载体；不用 ops/s 结案 |
| **用户** | 开/关 950PR；稀缺机时裁决 | — |

### 2.2 节奏（强制）

```text
读 KB/RG → TASK → 步骤认可 → 上机 → FEEDBACK → 刷新 KB/RG → 再读 → 下一刀|STOP
```

- **一刀一 TASK_ID**；未 FEEDBACK、未刷完 KB/RG，不得发下一刀。  
- 同轮禁止并行多路 NPU 傻等整表（fail-fast）。

### 2.3 知识库写法（给人与 Agent）

- **人话、短句、少层级**：写「现在知道什么 / 试过什么 / 下一刀该信什么」。  
- **精炼**：不复制过程设计长文；不堆与平台 KB 重复的公理。  
- **失败优先**：证伪条目比成功口号更重要。  
- **每刀一行台账** + 必要时改「仍开放的判断」「导演下一刀提示」。

### 2.4 `TASK` 机读模板

```yaml
TASK:
  id: "B00|B01|R01|…"          # 以实验列表 ID 为准
  route: "B|R|H|P3"
  intent: "<一句话假设>"
  carrier:
    tree: "ascend950-tests/probe-stable-ops-950"
    route: "aiv-ntt"
    op: "kem-encaps"
    param: "768"
    MI: 1
  brick: "profile|keccak-vf|samplentt-xof|basemul-vf|scalar-pipe|other"
  change_scope: "<允许改的路径>"
  forbid: ["sed-port", "mix-handshake-break", "ops/s-verdict", "merge-batch-tree", "tag5t-full-replace"]
  measure:
    primary: "SigmaTD_us"
    brick_metric: "brick_wall_us"
    compare_to: "BASELINE_E2E|BASELINE_BRICK|<prior TASK>"
  accept:
    functional: "liboqs_or_golden_PASS"
    brick_pct_min: 20            # 改码刀默认；B00 可空
    e2e_pct_min: null            # 冲 e2e 的刀用 10
  budget: {knife_index: N, n_max: 8}
  cannbot: "sync_audit|api_bp|skip"
  kb_rg_writeback: true          # 本刀结束后必须 true
```

### 2.5 `FEEDBACK` 机读模板

```yaml
FEEDBACK:
  task_id: "B00|B01|…"
  result: "PASS|FAIL|BLOCKED|INVALID"
  functional: "PASS|FAIL|SKIP"
  metrics:
    baseline_e2e_us: <float>
    e2e_us: <float>
    e2e_delta_pct: <float>       # (base-new)/base*100；正=变快
    brick_base_us: <float|null>
    brick_us: <float|null>
    brick_delta_pct: <float|null>
  evidence: {stamp: "...", log_paths: [], npu_host: "..."}
  hypotheses: {supported: [], falsified: []}
  kb_rg_refreshed: true          # 导演确认已刷新后才可排下一刀
  side_effects: []
  cannbot_status: "ran|skipped_missing_thirdparty|n/a"
  director_ask: "CONTINUE候选|RETARGET建议|STOP申请|无"
```

---

## 3. 目标与度量契约

### 3.1 是 / 否

| 是 | 否 |
|----|-----|
| MI=1 · ΣTD 主栏 | 批处理 ops/s 结案 |
| 相对 **本树 stable-port 同算子** 前后比 | 对 910 横比冒充 RegTensor 收益 |
| 砖块 + e2e **双看** | 只报一块 |
| R1 VF 积木重写 | sed / 拆 MIX / Tag5T 首刀整换 / merge 批处理树 |

### 3.2 公式

\[
\Delta\%_{e2e}=\frac{\Sigma TD_0-\Sigma TD_1}{\Sigma TD_0}\times 100,\quad
\text{STOP\_SUCCESS}\iff
\begin{cases}
\text{functional PASS}\\
\Delta\%_{brick}\ge 20\\
\Delta\%_{e2e}\ge 10\\
\text{forbid 未破}
\end{cases}
\]

更高收益只记录，不作硬门禁。权威目标%以**实验列表**为准。

### 3.3 为何是 10% 而不是 50%

1. 用户要求先不高不低；列表已钉 **10% / 20%**。  
2. stable-port 无单核代差；纯标量拧哈希对 e2e 帮助有限。  
3. 一砖在热路径上有足够占比时，10% e2e 可穿透；50% 需多砖或换映射（Tag5T 整换已缓）。

---

## 4. 资产与每刀回写

| 资产 | 路径 |
|------|------|
| 实验列表（目标%·分支权威） | `docs/notes/rg-950-regtensor-single-op-实验列表.md` |
| 过程设计（本文） | `docs/notes/rg-950-regtensor-single-op-实验过程设计.md` |
| 战役 KB（人话） | `docs/notes/rg-950-regtensor-single-op-kb.md` |
| 推理图 | `docs/specs/reasoning-graphs/rg-950-regtensor-single-op.yaml` |
| 平台 KB | `docs/notes/kb-pqc-opt-950PR.md` |
| 日纪要 | `qa/YYYY-MM/YYYY-MM-DD-Encaps单用例-*.md` |
| 批处理 VF | **只读参照**，禁止 merge |

**每刀强制**：同轮刷新战役 KB（台账一行 + 开放判断/下一刀提示）+ RG 节点 status/deps；STOP_* 同样刷新。导演排下一刀前必须重读二者。

---

## 5. 相位与入口

### 5.1 相位

| Phase | 内容 | 占 N_MAX？ |
|-------|------|-----------|
| **B00 / 剖面** | 重锁 ΣTD₀；热段排序 | **否** |
| **改码刀** | B01… / R… / H…；砖块≥20% 或书面切路 | 是（≤8） |
| **冲 e2e** | 挂接或第二热段，冲 ≥10% | 计入上栏 |
| **P3** | STOP_SUCCESS / STOP_EXHAUSTED + 收官回写 | — |

### 5.2 入口与权威队列

**权威分支与刀号见实验列表**（B00→B01→… / R / H）。过程设计不另维护第二套刀序。  
开卡第一刀：**B00**。是否上 RegTensor 由 B00/B01 归因决定，不预设跳过 B。

---

## 6. cannbot 挂钩

| 时机 | 建议 | 现状 |
|------|------|------|
| 改同步/握手前 | `ascendc-sync-audit` | 若 `thirdparty/cannbot-skills` 缺失 → FEEDBACK 标 `skipped_missing_thirdparty`，**禁止假装已审计** |
| API/VF 用法 | `ascendc-api-best-practices` | 同上 |
| hang | `ascendc-crash-debug` | 同上 |
| RG | `rg_validate.py` | 本仓 `thirdparty/reasoning-graph-skill` 可用则每轮回写后跑 |

开刀前主控应尝试恢复 cannbot-skills；未恢复则敏感刀仍可进行但须明示 skipped。

---

## 7. 回溯与图谱刷新

| 事件 | KB | RG |
|------|----|----|
| 砖块达标 | 记机制+代价 | `supported`；打开 hang-through |
| 砖块失败 | **失败优先** | `falsified`；禁同假设烧刀 |
| 砖块涨、e2e 不涨 | 「占比不足」 | 边：`brick_gain ↛ e2e`；RETARGET |
| 正确性红 | 停挂接 | `blocked`；回退旁路 |
| RETARGET | 弃哪条开哪条 | 改 deps；旧节点 `retired` 留史 |
| STOP_* | 战役总结 | 根目标 `achieved\|exhausted` |

**预置禁复验**：sed-port；拆 MIX；Tag5T 首刀整换；ops/s/满核56 结案；纯标量 SHA3 微优化当 R1（R4 已证）。

---

## 8. 导演决策表

| 条件 | 裁决 |
|------|------|
| 功能 FAIL / hang | RETARGET 缩 scope 或 BLOCKED→用户 |
| 改码刀 brick≥20% ∧ PASS | 按列表分支 CONTINUE（或已 e2e≥10%→STOP_SUCCESS） |
| brick∈[10,20) | 允许同墙再收紧一轮（如 B01b/R01b）；再低则切路 |
| brick&lt;10% 且非「书面须 VF」 | RETARGET 换手段/换墙 |
| e2e≥10% ∧ brick≥20% ∧ PASS | **STOP_SUCCESS** |
| e2e∈[5,10) 且砖块已够 | CONTINUE 叠第二热段或挂接；近 N_MAX 评估 |
| e2e&lt;5% 且砖块已够 | RETARGET（占比失败） |
| 刀序≥N_MAX **且** B/R/H **各方向均达退出态**（PASS/FAIL/EXHAUST 有记录） | **STOP_EXHAUSTED** |
| 仅「看起来到不了 10%」或单路线暂尽 | **禁止**提前 P3-X；切下一未闭合路线，机时勿空 |
| 未刷新 KB/RG 就要发下一刀 | **拒绝** |
| sed / 拆握手 / ops/s 结案 | **拒绝** + KB 红旗 |

决策前：**重读战役 KB「台账 / 证伪 / 开放判断 / 下一刀提示」与 RG active 节点**。

---

## 9. 待命检查单（开刀前）

- [x] TARGET 10% / 砖块 20%（实验列表已钉）  
- [ ] 950PR 可达（HiDevLab / SSH）  
- [x] 战役 KB 人话骨架；RG 已有  
- [ ] cannbot-skills 恢复或显式 skipped  
- [x] 导演可 resume；首刀对齐 **B00**  

**开卡后**：导演读 KB/RG → 发 B00 → 闭环至 STOP_*；每刀必刷 KB/RG。

---

## 10. 与旧经验的对齐

| 经验 | 本战役落地 |
|------|------------|
| 先例子+目标再实验 | 列表 Encaps-768 · 10% |
| 每刀刷 KB+RG 再排刀 | §1 / §2.2 / §4 |
| KB 人话精炼 | §2.3；战役 KB 正文 |
| cannbot 门禁 | §6 |
| 一刀一反馈 | TASK/FEEDBACK |
| R4 e2e 不涨 | 双门禁；先 B 再决定是否 R |
