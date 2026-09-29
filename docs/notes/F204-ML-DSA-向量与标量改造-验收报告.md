# F204 ML-DSA · 向量与标量改造 — 验收报告（Acceptance）

**角色**：独立验收评审员（非实现者）  
**对照计划**：[F204-ML-DSA-向量与标量改造实验计划.md](F204-ML-DSA-向量与标量改造实验计划.md)  
**KB**：[F204-ML-DSA-arith-vec-kb.md](F204-ML-DSA-arith-vec-kb.md)  
**探针 STATUS**：`ascendc-tests/probe-f204-aiv-ntt-arith-vec/STATUS.md` · Sign `probe-f204-aiv-ntt-sign-device/STATUS.md` · KeyGen `probe-f204-aiv-ntt-keygen-device/STATUS.md`  
**RG**：`docs/rg-mldsa87-sign-internal.yaml` · viz `docs/rg-mldsa87-sign-internal.viz.html` · 底座 `docs/specs/capability-graph/rg-capability-base.yaml`  
**CT**：`docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml`（`next_action=Stop` · `M_probe=[]` · stage_review=PASS）  
**评审范围**：续波 **Sign Wire V1 CPU+SIM** + **V2-A hybrid** + **官方 RG** + **cannbot 诚实登记** + formal-method 阶段门禁  
**日期**：2026-09-29（Wire/V2-A · stage-gate r2）  
**硬门禁**：图谱只许 `thirdparty/reasoning-graph-skill`；联用 `thirdparty/cannbot-skills`；禁假 `Mul(int32)` 冒充 64-bit mont  
**阶段门禁**：[`reviews/T-MLDSA-87-SIGN-Probe-ARITH-WIRE-V1-20260929.md`](../specs/closure-tables/reviews/T-MLDSA-87-SIGN-Probe-ARITH-WIRE-V1-20260929.md) → **PASS_WITH_NITS**（r1 FAIL→r2）

---

## Verdict

**PASS_WITH_NITS**

本波功能证据成立：Sign Wire V1 **CPU+SIM ACVP 字节一致**；SIM tick **6637690 ≤ 基线 6710050**（≈−1.08%，不回退）；KeyGen Wire **4406339**（嵌前 4668183）维持上波结论。  
可选 V2-A hybrid：**CPU 0-diff + SIM PASS**，tick 642024 vs scalar 490279 → **REJECT（慢 ≈31%）**；路径为 2-limb `Mul` + lane `int64` mont，**非**假截断 Mul。W1 ADOPT / V2-B REJECT **未推翻**。  
官方 `rg_validate` 对战役 YAML + 能力底座均为 OK；KB 已同步 V2-A REJECT 与 cannbot 诚实说明。  

**Nits（r1 已整改；权威以 CT/INDEX/STATUS/viz 为准）**：

1. ~~viz 滞后~~ → 已 `rg_viz` 重出并同步 `:8765`。  
2. ~~Sign STATUS 未记 Wire tick~~ → 已写 **6637690**。  
3. ~~CT cannbot 状态码~~ → `skipped_no_handshake_change`。  
4. ~~graph/base 滞后句~~ → 已刷 Wire/V2-A REJECT。  
5. ~~`F-POINTWISE-SCALAR`~~ → 已区分 Reduce32 Wire / 点积标量。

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
| **W2** | V2-B/V2-A 均 REJECT（见 §7.3） | **通过（REJECT）** |
| **W3** | Wire V1 KeyGen+Sign 已跑（见 §7.2） | **通过（带 STATUS/viz nit）** |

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

*Acceptance only · 未改生产内核 · 未 push · 2026-09-29 resume（W1 段）*

---

## 7. 续波：Sign Wire V1 + 可选 V2-A（2026-09-29）

### 7.1 上波结论复核（勿推翻）

| 结论 | 本波核对 |
|------|----------|
| W1 Reduce32/Caddq **ADOPT** | 维持；微探针 STATUS / artifact `arith-vec-sim-ticks.txt` 未改数字 |
| V2-B pointwise **REJECT**（慢 17%） | 维持；490279→573324 |
| KeyGen Wire V1 SIM **4406339**（嵌前 4668183） | 维持；`/tmp/keygen-arith-sim.out` · KeyGen STATUS |
| Sign Wire V1 CPU PASS；本波要 SIM | **本波补齐**（见 §7.2） |

未见反例，**不推翻**。

### 7.2 Sign Wire V1（`probe-f204-aiv-ntt-sign-device`）

| 项 | 证据 | 判定 |
|----|------|------|
| 嵌法 | INTT 入口 `InttPolyPreReduce32` → `MlDsaReduce32`（UB）；点积仍标量 `MontgomeryReduce(int64)` | 与 KeyGen Wire 同构；**非**嵌 V2 |
| CPU | `/opt/cursor/artifacts/sign-wire-v1-cpu.log` · ACVP tg12 tcId=166 · `[OK] sig match 4627B` · `[SUCCESS] … (cpu)` | **PASS** |
| SIM | `/opt/cursor/artifacts/sign-wire-v1-sim.log` · `[INFO] Total tick: 6637690` · sig match 4627B · `[SUCCESS] … (sim)` · wall≈934s · budget 1800 | **PASS** |
| vs 嵌前 Gather-INTT | **6637690 ≤ 6710050**（≈**−1.08%**） | **不回退**（门禁满足） |
| 用例根 stray dump | 无 OPPROF/core dump 落根 | **PASS** |

摘要文件：`/opt/cursor/artifacts/arith-vec-wire-v1-acceptance-ticks.txt`。

**验收意见**：Sign Wire V1 功能+性能门禁通过。Sign `STATUS.md` **未回写** Wire tick（仍 6710050）→ nit，不改本 Verdict 的功能判定。

### 7.3 可选 V2-A（微探针）

| 项 | 证据 | 判定 |
|----|------|------|
| 实现 | `PointwiseMontVecV2A`：2-limb `B=2^11` 向量 `Mul` schoolbook + **lane** `MontgomeryReduce(int64)`（hybrid） | 计划「3-limb 真宽积」因 `And`/`Xor`/`Or`/`Not` **无 int32** 不可行；KB/`F-AND-INT32-BLOCKED` 已披露 |
| CPU 0-diff | `/opt/cursor/artifacts/arith-vec-v2a-cpu.log` · `verify_result: PASS` | **PASS** |
| SIM | tick **642024** · PASS · `/opt/cursor/artifacts/arith-vec-v2a-sim.log` | **PASS（正确性）** |
| vs scalar 490279 | ≈**慢 31%**（亦慢于 V2-B 573324） | **REJECT**（与 STATUS/KB/`D-REJECT-V2A` 一致） |
| 假 Mul？ | limb `Mul` 仅乘 11-bit 肢；完整积用 int64 组装后再 mont | **未发现**假 `Mul(int32)` 冒充 64-bit mont |

**验收意见**：可选 V2-A 已出 A/B，判决 REJECT 成立；**禁止**据此嵌整包。Wire 仅 V1 定调正确。

### 7.4 假 Mul / 分类硬门禁

| 检查 | 结论 |
|------|------|
| Wire 热路径 Reduce32 | `MlDsaReduce32` = Adds/Shift/Muls/Sub；无 Mul 冒充 mont |
| Sign/KeyGen 点积 | 仍标量 `int64` mont（`dsa_gm_*.hpp`） |
| V2-A | hybrid 宽积 + int64 mont；非截断 Mul |
| SHA3 / bit-pack / NTT 主路径 | 本波未强推向量 |

### 7.5 RG / 能力底座 / KB

| 资产 | 检查 | 判定 |
|------|------|------|
| `rg_validate` 战役 YAML | `python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml docs/rg-mldsa87-sign-internal.yaml` → **结构一致性 OK** | **PASS**（官方 skill，无自造 fallback） |
| `rg_validate` 底座 | 同脚本对 `rg-capability-base.yaml` → OK | **PASS** |
| `scripts/check_rg_dag.py` | 委托官方 validate；缺 skill 硬失败 | **PASS**（门禁仍在） |
| viz HTML | 官方工具名为 **`rg_render`**（非口语 `rg_viz`）；仓库 viz **未含** `D-REJECT-V2A` 等新节点；YAML mtime 晚于 viz | **nit** — 须重跑 `rg_render` |
| 节点定调 | `D-ARITH-W1`/`D-REJECT-V2B` inactive；`D-ADOPT-V1` + `D-REJECT-V2A` active；`Q-NEXT.answered_by=D-REJECT-V2A` | **PASS**（定调正确；双 active 为 ADOPT+REJECT 并存，可接受） |
| KB | §3 含 V2-A REJECT 数字；§4 cannbot 诚实段；§5 Wire 动作 | **PASS**（相对本波） |
| 底座 `rg-capability-base` | 仍有「另开 3-limb V2-A」旧句 | **nit** |

### 7.6 cannbot / CT

| 检查 | 实态 | 判定 |
|------|------|------|
| `thirdparty/cannbot-skills` | **已在**（含 `ops/ascendc-sync-audit`） | — |
| KB 登记 | `ascendc-api-best-practices` → And int32 blocked；`sync-audit` **未跑**（无 SoftSync 变更）· `skipped_no_handshake_change` | **诚实** |
| CT `T-MLDSA-87-SIGN` | `cannbot.status: skipped_missing_thirdparty`；warn「cannbot thirdparty 可能缺失」 | **nit / 不诚实理由** — 未假装已审计（好），但「缺失」理由过时；应改为与 KB 一致的 Warn |
| CT `next_action` | 仍 `Probe` / head=`C-DSA-ARITH-VEC`；`permit=DENIED` | **PASS**（非空喊 Certify） |

### 7.7 波次状态板（本 resume）

| Wave | 状态 | 验收 |
|------|------|------|
| W0–W1 | ADOPT Reduce32/Caddq | **通过**（上波） |
| W2 V2-B | REJECT 慢 17% | **通过（REJECT）** |
| W2 V2-A | REJECT 慢 31%（hybrid） | **通过（REJECT）** |
| W3 Wire V1 KeyGen | tick 4406339 | **通过**（上波+本波复核） |
| W3 Wire V1 Sign | tick 6637690 · ACVP CPU+SIM | **通过（带 STATUS 回写 nit）** |
| W4+ | Decompose/pack 可选 | **未评** |

### 7.8 对父代理的整改要求（文档卫生 · 可 resume）

1. `rg_render` 重出 `docs/rg-mldsa87-sign-internal.viz.html`（及如需同步的底座 viz）。  
2. Sign STATUS：记 Wire V1 tick **6637690**、ACVP 日期、vs 6710050。  
3. CT：`cannbot.status` / warn 改为「skills 在位；sync-audit 未跑因无 handshake 变更」——**不得**再写 missing_thirdparty。  
4. `graph.yaml` / `rg-capability-base` / `F-POINTWISE-SCALAR`：回写 Wire 已绿 + V2-A REJECT；区分 Reduce32 已嵌 vs 点积标量。  
5. 勿嵌 V2-A/V2-B；勿升 Γ / 勿 push（除非用户另令）。

---

*Acceptance only · 未改生产内核 · 未 push · 2026-09-29 Wire/V2-A resume*
