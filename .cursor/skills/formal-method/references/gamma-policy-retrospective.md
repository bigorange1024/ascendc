# \(\Gamma\) 策略：追溯认可（retrospective）

> 用户拍板（2026-09-25）：实验推进期 **先不升 certified**；按 **tests_ok 推论**继续 Probe。  
> **实验成功** → 再批量追溯升 \(\Gamma\)；**实验失败/中止** → **不必**再认证升级。

与「每 Probe 一刀就 Certify」正交；写进 CT.`gamma_policy` 后 Agent 必须遵守。

---

## 1. 两种集合

| 符号 | 定义 | 用途 |
|------|------|------|
| \(M_{\mathrm{cert}}\) | \(\mathrm{Dep}^*\setminus\Gamma\)（candidate 一律算缺证） | **写** `examples/` 的 PermitCode；PENDING 清单；追溯升 Γ 的对象 |
| \(M_{\mathrm{probe}}\) | \(\{id\in\mathrm{Dep}^*:\mathrm{tests\_ok}=\mathsf{false}\}\) | **retrospective 下**选下一刀 Probe 队首；已 `tests_ok` 的积木可被后续 Probe **推论依赖** |

硬约束不变：

- 缺项 id **必须**已在 `graph.yaml` 登记（禁止脑补）。  
- `tests_ok` 仍要真实 evidence；Agent **不得**擅自 `certified`。  
- Forbidden / 零垫 / 抄 KEM 当 DSA：不因本策略放宽。

---

## 2. CT 字段

```yaml
gamma_policy: retrospective   # 或 immediate（默认：齐 tests_ok 就推 Certify）
```

| 值 | Next 行为 |
|----|-----------|
| `immediate`（默认） | Probe 齐 evidence → 倾向 `next_action=Certify` |
| `retrospective` | Probe 齐 evidence → **跳过 Certify**，`next_action=Probe` 打 \(M_{\mathrm{probe}}\) 队首；仅当 \(M_{\mathrm{probe}}=\emptyset\) 且准备收工/Write 时进入 `Certify`（批量追溯）或 `Stop` |

`PENDING_CERT.md`：retrospective 下仍可 **登记** tests_ok 行（审计），但注明「延后确认，勿催升 Γ」。

---

## 3. PermitCode / Write

```text
写 examples/  ⟺  仍要 PermitCode ∧ customspec
PermitCode     ⟺  M_cert=∅ ∧ Seams⊆Γ ∧ ForbiddenHit=∅ ∧ C
```

retrospective **不**自动把 `tests_ok` 当成已入 \(\Gamma\)。  
收工路径：

1. \(M_{\mathrm{probe}}=\emptyset\) 且阶段评估 PASS → 请用户 **追溯认可**（批量 `确认 certified: …`）→ \(M_{\mathrm{cert}}=\emptyset\) → 再 Write；或  
2. 用户明确「实验中止 / 失败」→ CT `aborted`，**不**升 Γ，candidate 留档审计。

禁止：在 \(M_{\mathrm{cert}}\neq\emptyset\) 时假装 GRANTED。

---

## 4. 成功 / 失败处置

| 结局 | \(\Gamma\) | 产物 |
|------|------------|------|
| 实验成功 | 用户批量追溯确认 PENDING 中本 T 相关 id | 共享库/探针/笔记按 artifact-ledger **保留**；CT archived |
| 实验失败或中止 | **不升** cert；PENDING 标注 `deferred_abandoned` | CT `aborted`；探针可迁 history/frozen；节点 id 保留不断史 |

---

## 5. 与阶段门禁

- 每刀 **Probe** 仍可跑 stage-gate（管理/越界/证据）。  
- **Certify-prep** 门禁在 retrospective 下延后到收工批量确认前；勿每刀催用户点 certified。

---

## 6. 汇报一句

```text
gamma_policy=retrospective  M_probe=…  M_cert=…  next=Probe(…)  （不催升 Γ）
```
