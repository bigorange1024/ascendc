# RegTensor 单用例加速 · 实验过程设计

| 项 | 内容 |
|----|------|
| **战役** | `rg-950-regtensor-single-op` |
| **状态** | **规划已定 · 待用户确认 TARGET_% 并开 950PR 后开刀**（本文件不下发上机刀） |
| **平台** | Ascend950PR · `ascend950-tests/probe-stable-ops-950` |
| **推理图** | [`docs/specs/reasoning-graphs/rg-950-regtensor-single-op.yaml`](../specs/reasoning-graphs/rg-950-regtensor-single-op.yaml) |
| **平台 KB** | [`kb-pqc-opt-950PR.md`](kb-pqc-opt-950PR.md) |
| **战役 KB** | [`rg-950-regtensor-single-op-kb.md`](rg-950-regtensor-single-op-kb.md)（开刀前建骨架） |
| **实验导演** | Cursor subagent（Experimental Director）；resume 用当轮 Agent ID |
| **上机执行** | 主控 Agent（本会话） |
| **刷新** | 2026-11-09 · 与导演共创定稿 |

---

## 0. 导演决议摘要（默认契约）

| 项 | 默认值 | 理由 |
|----|--------|------|
| **TARGET_E2E_PCT** | **15%** | stable-port 无代差 + SHA3 R4 e2e≈持平 → 50% 虚高；15% 约等于「一砖穿透」量级 |
| **TARGET_BRICK_PCT** | **30%** | 孤立 VF 砖块相对同段标量；低于此不值得强行挂 e2e |
| **N_MAX** | **8** | 含失败刀；不含 Phase0 纯测；留 RETARGET 预算 |
| **载体** | **KEM Encaps-768 · aiv-ntt · MI=1** | lean 表 ΣTD₀≈**835.54 µs**（P0 重锁定） |
| **首刀积木** | **Keccak/SHAKE permute VF** | 先原子核可归因；SampleNTT XOF 整包作刀2 |
| **主口径** | MI=1 **ΣTD** | 禁 ops/s、禁满核 56、禁 Host wall 结案 |
| **STOP_SUCCESS** | e2e≥15% ∧ 砖块≥30% ∧ 对拍 PASS ∧ 未破禁令 | 双看 |
| **STOP_EXHAUSTED** | 刀尽或手段穷尽仍未达标 | **仍刷新** KB/RG |

> **开 Phase1 前**：用户需对 TARGET_E2E_PCT（默认 15%）一句确认或改数。改数则重锁契约，不静默开刀。

---

## 1. 总流程（推理 ↔ 实验闭环）

```text
定目标% ──► 沉淀 KB + RG 推理路径 ──► 导演排实验队列
                │
                ▼
        ┌──► 导演下发 TASK ──► 主控上机（编/对拍/量 ΣTD）
        │         │
        │         ▼
        │      FEEDBACK（机读）
        │         │
        │         ▼
        │      导演分析：CONTINUE / RETARGET / STOP_*
        │         │
        │         ├── STOP_SUCCESS ──► 刷新 KB/RG/纪要 ──► 收官
        │         ├── STOP_EXHAUSTED ──► 刷新 KB/RG/纪要 ──► 中止
        │         └── CONTINUE/RETARGET ──► 回写图谱节点 ──┘
        │
        └── 达成或中止前：上机实验不停；禁止空转规划
```

与用户所述一致：**图谱不是纯推理**——每刀实验后回溯，改 deps/status，再推下一路径。

---

## 2. 角色与通信规范

### 2.1 角色

| 角色 | 做 | 不做 |
|------|----|------|
| **实验导演（subagent）** | 定目标/队列；发 `TASK`；读 `FEEDBACK`；裁决 CONTINUE/RETARGET/STOP_*；规定 KB/RG 回写 | 不上机改 NPU 树（除非主控委托） |
| **主控 Agent** | 收 TASK → 实现/上机/对拍/msprof → 回 FEEDBACK；落盘 KB/RG/qa | 不擅自改 TARGET/N_MAX/载体；不用 ops/s 结案 |
| **用户** | 确认目标%；开/关 950PR；稀缺机时裁决 | — |

### 2.2 节奏（强制）

```text
导演 TASK → 主控执行 → FEEDBACK → 导演裁决 → (下一 TASK | STOP_*)
```

- **一刀一 TASK_ID**；未收齐 FEEDBACK 不得发下一刀。  
- 同轮禁止并行多路 NPU 傻等整表（fail-fast）。

### 2.3 `TASK` 机读模板

```yaml
TASK:
  id: "R1-E0N"                 # R1-E01 … R1-E08；P0 用 R1-E00
  phase: "P0|P1|P2|P3"
  intent: "<一句话假设>"
  carrier:
    tree: "ascend950-tests/probe-stable-ops-950"
    route: "aiv-ntt"
    op: "kem-encaps"
    param: "768"
    MI: 1
  brick: "keccak-vf|samplentt-xof|basemul-vf|measure-only|other"
  change_scope: "<允许改的路径>"
  forbid: ["sed-port", "mix-handshake-break", "ops/s-verdict", "merge-batch-tree", "tag5t-full-replace"]
  measure:
    primary: "SigmaTD_us"
    brick_metric: "brick_wall_us"
    compare_to: "BASELINE_E2E|BASELINE_BRICK|<prior TASK>"
  accept:
    functional: "liboqs_or_golden_PASS"
    brick_pct_min: 30            # P1 强制；P0/P2 可空
    e2e_pct_min: null            # P2/P3 用 15
  budget: {knife_index: N, n_max: 8}
  cannbot: "sync_audit|api_bp|skip"
  kb_rg_writeback: true
```

### 2.4 `FEEDBACK` 机读模板

```yaml
FEEDBACK:
  task_id: "R1-E0N"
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
\Delta\%_{brick}\ge 30\\
\Delta\%_{e2e}\ge 15\\
\text{forbid 未破}
\end{cases}
\]

拉伸目标 20% e2e：**只记录，不作硬门禁**。

### 3.3 为何默认 15% 不是 50%

1. 950 移植相对 910 **无单核代差**（中位≈1×）。  
2. SHA3 **R4 标量**优化 e2e≈持平 →「动哈希外壳」≠ e2e。  
3. Encaps-768 aiv ≈835 µs；单砖即使 −40%，若哈希占比 ~40%，e2e 约 −16% → **15% 是一砖穿透量级**。  
4. 50% 需多砖或换算法映射（Tag5T 整换已缓）。

---

## 4. 资产与每刀回写

| 资产 | 路径 |
|------|------|
| 过程设计（本文） | `docs/notes/rg-950-regtensor-single-op-实验过程设计.md` |
| 战役 KB | `docs/notes/rg-950-regtensor-single-op-kb.md` |
| 推理图 | `docs/specs/reasoning-graphs/rg-950-regtensor-single-op.yaml` |
| 平台 KB | `docs/notes/kb-pqc-opt-950PR.md` + yaml |
| 日纪要 | `qa/YYYY-MM/YYYY-MM-DD-RegTensor单用例-*.md` |
| 批处理 VF | **只读参照**，禁止 merge |

**每刀强制**：FEEDBACK 同轮写 KB 一条（失败优先）+ RG 节点 status/deps；STOP_* 也必须刷图谱与 KB。

---

## 5. 相位与初始队列

### 5.1 相位

| Phase | 内容 | 占 N_MAX？ |
|-------|------|-----------|
| **P0** | 重锁 ΣTD₀ / brick₀；骨架 KB/RG；功能 spot | **否** |
| **P1** | 砖块 VF ≥30% | 是 |
| **P2** | 挂接 e2e，冲 ≥15% | 是 |
| **P3** | STOP_SUCCESS 或 STOP_EXHAUSTED + 收官回写 | — |

### 5.2 预排队列（可被导演回溯改）

| 刀 | ID | Phase | 假设 |
|----|-----|-------|------|
| — | R1-E00 | P0 | 基线可复现；锁定数字 |
| 1 | R1-E01 | P1 | Keccak/SHAKE permute VF ≥30% |
| 2 | R1-E02 | P1 | 该核挂进 SampleNTT XOF 仍正确且砖块不塌 |
| 3 | R1-E03 | P2 | 挂 Encaps-768 热路径，e2e 可见正收益 |
| 4 | R1-E04 | P1/P2 | e2e 不足则收紧 XOF 编排（仍 VF，不碰 Tag5T） |
| 5 | R1-E05 | P1 | basemul VF 砖块 ≥30%（第二候选） |
| 6 | R1-E06 | P2 | 双砖挂接冲 15% |
| 7–8 | R1-E07/08 | RETARGET | 按 FEEDBACK 改路径；用尽则 EXHAUSTED |

**首刀选 Keccak VF 而非 SampleNTT 整包**：原子核可归因；整包易把 rej/布局/GM 与 VF 混因（导演裁决）。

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
| P1 brick≥30% ∧ PASS | CONTINUE |
| P1 brick∈[15,30) | 再强化一轮；再低则 RETARGET 换积木 |
| P1 brick&lt;15% | RETARGET → basemul；keccak falsified |
| P2 e2e≥15% ∧ brick 仍≥30% | **STOP_SUCCESS** |
| P2 e2e∈[8,15) | CONTINUE 叠砖；近 N_MAX 则评估放弃 stretch |
| P2 e2e&lt;8% 且砖块已够 | RETARGET（占比失败） |
| 刀序≥N_MAX 或手段空 | **STOP_EXHAUSTED** |
| 有人提 sed/拆握手/ops/s 结案 | **拒绝** + KB 红旗 |

---

## 9. 待命检查单（开刀前）

- [ ] 用户确认 TARGET_E2E_PCT（默认 **15%**）或给出改数  
- [ ] 用户开 950PR（HiDevLab / 可达 SSH）  
- [ ] 战役 KB 骨架已建；RG 已挂战役节点  
- [ ] cannbot-skills 恢复或显式 skipped  
- [ ] 导演 subagent 可 resume；主控与导演对齐「下一刀 = R1-E00」  

**确认并开卡后**：主控拉起导演 → 导演发 R1-E00 → 上机不停，直至 STOP_SUCCESS 或 STOP_EXHAUSTED。

---

## 10. 与旧经验的对齐

| SHA3/Encrypt 经验 | 本战役落地 |
|-------------------|------------|
| 先目标再实验 | §0 契约 + 用户确认 % |
| KB + RG 挂知识点 | §4；失败优先 |
| cannbot 设计/门禁 | §6 |
| 一刀一反馈 | TASK/FEEDBACK |
| 达标或手段尽收官 | STOP_* + 刷新图谱 |
| R4 e2e 不涨的教训 | 砖块+e2e 双门禁；目标%保守 |
