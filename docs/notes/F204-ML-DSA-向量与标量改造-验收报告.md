# F204 ML-DSA · 向量与标量改造 — 验收报告（Acceptance）

**角色**：独立验收评审员（非实现者）  
**对照计划**：[F204-ML-DSA-向量与标量改造实验计划.md](F204-ML-DSA-向量与标量改造实验计划.md)  
**KB**：[F204-ML-DSA-arith-vec-kb.md](F204-ML-DSA-arith-vec-kb.md)  
**探针 STATUS**：`ascendc-tests/probe-f204-aiv-ntt-arith-vec/STATUS.md`  
**RG**：`docs/rg-mldsa87-sign-internal.yaml` · viz `docs/rg-mldsa87-sign-internal.viz.html`  
**CT**：`docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml`（`next_action=Probe` · `minimal_fill_head=C-DSA-ARITH-VEC`）  
**评审范围**：W0 收口复核 + **W1 CPU/SIM A/B + 图谱定调**（pointwise=W2，本轮不判 adopt）  
**日期**：2026-09-29（resume）  

---

## Verdict

**PASS_WITH_NITS**

W1（Reduce32/Caddq）证据充分：**CPU 四格 0-diff** + **SIM_DIRECT tick 与 artifact 一致** → **ADOPT 向量**成立；分类仍排除 SHA3/pack；未见假 int32 Mul。  
图谱已切到 `D-ADOPT-V1` → **W2/Wire**，CT `next=Probe` / head=`C-DSA-ARITH-VEC`，**非**空喊 Certify。  
Nits：RG 双 active（`D-ARITH-W1` 未收）、台账/INDEX 文案滞后、嵌入后整包 tick 须 W3 复核（GM 逐字 vs DataCopy 方法论已在 STATUS 说明）。

---

## 1. 分类审查（续）

| 检查 | 结论 |
|------|------|
| SHA3/SHAKE 是否被推成必向量 | **否** — 计划 X1；KB §2；RG `J-CLASSIFY-ARITH` / `D-ARITH-W1` 明示禁止 |
| bit-pack 是否必向量 | **否** — E4 / X；对齐 ByteEncode VEC=2 不采纳 |
| V1 adopt 是否越权覆盖 V2 | **否** — pointwise 仍标 W2；STATUS/KB 未对 pointwise 写 ADOPT |
| 假 int32 Mul 冒充 mont | **未发现** — W1 路径仅 Shift/Muls/Sub；mont 仅标量 `int64`（pointwise V2-B 注释保留） |

分类表（相对首轮）无退步。V3 `Power2Round` 仍无独立 A/B（遗留 nit，不阻断 W1）。

---

## 2. W1 证据核对

### 2.1 CPU（artifact）

| OP × IMPL | 日志 | 结果 |
|-----------|------|------|
| reduce32 × scalar/vector | `/opt/cursor/artifacts/arith-vec-reduce32-*-cpu.log` | `verify_result: PASS` · `[SUCCESS]` |
| caddq × scalar/vector | `/opt/cursor/artifacts/arith-vec-caddq-*-cpu.log` | 同上 |

与 STATUS「CPU 四格 PASS」、RG `F-W1-CPU-PASS` 一致。

### 2.2 SIM A/B

| OP | scalar tick | vector tick | 比 | STATUS 判决 | artifact |
|----|-------------|-------------|-----|-------------|----------|
| reduce32 | 365761 | 13303 | ≈27.5× | **ADOPT** | `arith-vec-sim-ticks.txt` 一致 |
| caddq | 332908 | 11828 | ≈28.1× | **ADOPT** | 同上 |

门禁「向量 tick ≤ 标量且正确」：**大幅满足**。KB §3 数字与 STATUS / RG `F-W1-SIM-AB` / 文件 `/opt/cursor/artifacts/arith-vec-sim-ticks.txt` 三方对齐。

### 2.3 方法论说明（STATUS 已写）

STATUS：「标量路径对齐 KeyGen/Sign（栈 poly + GM 逐字）；向量路径 DataCopy + VU。SIM tick 含搬运；比值作 adopt 依据充分。」

**验收意见**：说明到位，满足「是否披露同构差」要求。  
**保留 nit**：生产热路径若 poly 已在 UB/栈，相对增益可能小于微探针 27×；**W3 嵌入后须整包 SIM tick 相对嵌前不回退**（计划已有），不可用微探针倍率代替整包验收。

### 2.4 pointwise

STATUS / KB：标 **W2**，tick 空。artifact **无** pointwise SIM 产物。  
本轮 **不** 对 V2/V2-B 做 adopt；父代理勿用 W1 数字暗示点积已胜。

---

## 3. 图谱与台账定调

| 资产 | 期望 | 实态 | 判定 |
|------|------|------|------|
| `D-ARITH-W1` | W1 决策 | 仍 `status: active` | **nit** — 应收为 inactive/done |
| `F-W1-SIM-AB` | 事实节点 | verified + 数字正确 | **PASS** |
| `D-ADOPT-V1` | ADOPT V1；下一步 W2 | active；「嵌 KeyGen/Sign + W2 pointwise」 | **PASS**（允许 V1 先 Wire，与计划 W3「及通过的 W2」兼容） |
| `Q-NEXT` | 由最新决策回答 | 仍 `answered_by: D-ARITH-W1` | **nit** — 应改挂 `D-ADOPT-V1` |
| CT `T-MLDSA-87-SIGN` | 非空喊 Certify | `next_action: Probe` · `minimal_fill_head: C-DSA-ARITH-VEC` · `missing_probe: [C-DSA-ARITH-VEC]` · `permit: DENIED` | **PASS** |
| `C-DSA-ARITH-VEC` | 登记 MicroFill | candidate；`tests_ok: false`；evidence note 仍写「进行中」 | **nit** — 应注 W1 ADOPT + 待 W2 |
| `ascendc-tests/INDEX.md` | 挂探针 | 已挂；CPU/SIM 列仍「进行中 / —」 | **nit** — 应回写 W1 tick |
| viz HTML | 含新节点 | INJECTED 含 D-ARITH-W1 / F-W1-* / D-ADOPT-V1 | **PASS** |

**结论**：队首是 **Probe / arith-vec（W2 + V1 Wire）**，不是 Certify-prep 空转。双 active 决策与 Q-NEXT 挂旧节点是文档卫生问题，不推翻定调。

---

## 4. 波次状态板（验收视角）

| Wave | 状态 | 验收 |
|------|------|------|
| **W0** | INDEX 已挂；计划+RG+CT 齐 | **通过**（首轮阻塞已消） |
| **W1** | CPU+SIM ADOPT Reduce32/Caddq | **通过（带 nit）** |
| **W2** | pointwise 未出 SIM 表 | **未评** |
| **W3** | 未嵌生产内核 | **未评**（且本验收禁改内核） |

---

## 5. 对父代理的整改要求

### 应立刻（文档卫生 · 非阻塞 W2 开工）

1. RG：`D-ARITH-W1` → `inactive`/`done`；`Q-NEXT.answered_by` → `D-ADOPT-V1`；changelog 一句。  
2. `C-DSA-ARITH-VEC` evidence note / `graph.yaml` 顶栏 / INDEX SIM 列：写明 W1 ADOPT 数字 +「W2 pointwise 进行中」。  
3. `PENDING_CERT.md` 若仍写「CPU+SIM 齐后再…」且未区分 W1 已 ADOPT，改一句以免队首歧义。

### W2 / Wire 硬约束（持续）

4. pointwise：**禁**假 `Mul(int32)`；V2-B 不得单独充当「≥10% → 嵌全链」唯一依据。  
5. V1 Wire（若先于 W2）：`DSA_ARITH_VEC=1` + 标量回退；**ACVP CPU+SIM** + 整包 tick 不劣于嵌前。  
6. 勿动 SHA3 / SampleInBall / NTT/INTT / 真 pack 主路径。

### 非阻塞遗留

7. `ARITH_REPEATS` 原地近恒等（首轮已提）；计划 Golden 措辞仍含 `f204_mod_q` 歧义；V3 缺 A/B。

---

## 6. 首轮（W0 骨架）摘要

当时 Verdict 亦为 `PASS_WITH_NITS`（INDEX 未挂、STATUS 空）。本 resume：**INDEX 已挂、W1 表已填、ADOPT 有 tick 证据** — 首轮阻塞项关闭。

---

*Acceptance only · 未改生产内核 · 未 push · 2026-09-29 resume*
