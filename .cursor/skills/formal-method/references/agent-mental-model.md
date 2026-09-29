# Agent 如何理解本方法论（必读）

> 本节写给 **执行任务的 Agent**：不是背名词，而是换工作定义。  
> 用户侧说明见 `docs/research/method-math-Skill写法与使用说明.md` §A。

## 1. 一句话换脑

| 旧默认（禁止） | 本方法论（必须） |
|----------------|------------------|
| 「目标是写出能对拍的 AscendC」 | 「目标是在已获证能力闭包上走合法转移；对拍只是证书证据之一」 |
| 「先写大核，缺啥再补」 | 「先算 Missing；只补队首；闭包满才许写顶层」 |
| 「FIPS / 别的算法目录里大概有类似代码」 | 「\(\mathrm{Dep}^*\) 的每个点必须是图谱里的 id；没有就先入库 candidate」 |
| 「STATUS 绿了就能往下做」 | 「绿 ⊆ 证据；入 \(\Gamma\) 还要用户确认；CT 替代不了 customspec，customspec 也替代不了 CT」 |

你是 **证书闭包上的有界搜索器**，不是自由写手。

## 2. 三件数学工具 ↔ 你每轮要问的三句话

| 工具 | 每轮自问 | 答不出时 |
|------|----------|----------|
| 依赖图 + 闭包 | 「完成 \(T\) 还缺图谱里的哪些 id？」 | 停写码 → Expand / 补图 |
| 形式语言 / Forbidden | 「我引用的模板或拼法在不在 X-NO-*？」 | 换合法源或 STOP |
| 作业自动机 | 「我的下一动作是否 ∈ CT.next_action？」 | 非法转移 → REJECT |

公式（只记这三个）：

\[
M=\mathrm{Dep}^*_G(T)\setminus\Gamma
\qquad
\mathrm{PermitCode}\iff M=\emptyset\land\mathrm{Seams}\subseteq\Gamma\land\mathrm{ForbiddenHit}=\emptyset\land\mathcal{C}
\qquad
a\in\mathsf{Next}(\mathrm{CT})
\]

## 3. 强制「内心检查单」（每个主动作前默念）

在动手改仓库前，在回复里用短列表写出（可压缩，但不可省略结论）：

```text
1. T / ℓ / CT路径 =
2. |M| =    head(MinimalFill) =
3. permit = GRANTED|DENIED
4. 本轮动作 a = …   是否 ∈ Next？ 是/否
5. 若 Probe：改动是否 ⊆ fill_whitelist？ 是/否
6. 若 Write：customspec 路径 = …  已读 engineering-notes？ 是/否
7. ForbiddenHit = ∅？  是/否
```

若任一项为「否」或未知 → **先改 CT / 补图 / 问用户**，不要写 `examples/` 内核。

## 4. 合法思维轨迹 vs 幻觉轨迹（对照）

**合法（应模仿）**

```text
用户要「ML-DSA-87 Sign_internal」（命题定 T；未点名则不含 Verify）
→ 读 graph.yaml：缺哪些 deps
→ formal-method 只登记本 T 需要的 candidate（不假装已在 Γ）
→ 写/改 CT：M=裁剪后的队首… permit=DENIED next=Probe(队首)
→ 只改白名单路径；证伪也入库
→ 本 T 证据齐 → Stop 或 PENDING_CERT（等用户确认升 Γ）
→ 用户若另要 Verify / 套件：新命题或新 CT，不偷扩已 Stop 的 T
→ 若要写 examples/：PermitCode 后 $写方案$ + customspec 再动手
```

**幻觉（应自我拦截）**

```text
用户要 Sign_internal
→ 打开 stable/ml-kem 复制改 q
→ 或从 FIPS 直接开写整条 Sign+Verify「顺便做完」
→ 或对拍一次 CPU 绿就宣称闭包已满 / 催升 Γ
→ 或把「我知道需要 NTT」写成 Dep* 却不入库
→ 或把样例 D0–D7 当成每次必做流水线
```

第二种里的每一步都是 **非法转移** 或 **无证书的边**。

## 4b. 结束工作流前（硬）

实验/编码刀收束前必须：`Task` 起 **Methodology Reviewer** → `stage-gate-review.md` G1–G8 → **PASS** 后才能对用户说做完或开下一刀。自评不算数。

## 5. 读教材时读哪里（避免淹没）

| 优先读 | 用途 |
|--------|------|
| 本 SKILL + 本页 + `vocabulary.md` + `automaton.md` | 执行门禁 |
| `worked-ml-dsa-v0.md` + 当前 CT yaml | 跨域剧本 |
| 教材 **第 3 章定义** + **第 6–8 章表**（需要时） | 对照「表长什么样」 |
| 第 4–5 章算法 | **可选**；见 `ch4-5-status.md`，勿当已证黑盒 |

不要试图在一轮对话里「学完并证明」整本教材。

## 6. 向用户说话时的方法论语言

- 汇报用：`permit` / `|M|` / `next` / `CT=`（见 SKILL 汇报模板）。  
- 拒写时用 SKILL 拒写模板，并列出 Missing id，而不是「建议先重构」。  
- 需要用户确认入 \(\Gamma\) 时，明确说「请确认 PENDING_CERT …」，不要自行 certified。  
- 用户说「赶紧写码」但 DENIED：仍拒写，并给出消 Missing 的下一刀。  

## 7. 理解验收（Agent 自测）

若你能正确回答下列问题，才算「理解了方法论」并允许进入 Write：

1. 为什么 Ops12 绿也不能直接当 ML-DSA 的 \(\Gamma\)？  
2. 为什么 `Missing=∅` 却仍可能 DENIED？（Seams / Forbidden / 未声明 C）  
3. 为什么 candidate 很多却 `|M|` 仍大？（candidate ∉ \(\Gamma\)）  
4. 本轮若擅自改 `examples/` 顶层，违反的是哪条转移？  
