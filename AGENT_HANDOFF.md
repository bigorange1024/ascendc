# AGENT_HANDOFF

**日期**：2026-09-30  
**分支**：`cursor/mldsa-keygen-pk-gm-flush-5806`  
**机时**：**不用了**

---

## ★ 当前真相

### KeyGen 多参数组
| T | 状态 | 备注 |
|---|------|------|
| T-MLDSA-87-KEYGEN | Stop（既有） | — |
| T-MLDSA-44-KEYGEN | **Stop** | SIM tick 1577075 |
| T-MLDSA-65-KEYGEN | **Stop** | SIM tick 2761251 · η=4 |

### 下一刀
**`T-MLDSA-65-SIGN` Expand**（须参数影响分析；γ₁=2¹⁹、γ₂=(q-1)/32）

### 纪律
permit=DENIED → 禁 examples/；retrospective 不催升 Γ；Reviewer 强制。

---

## ★ 复现
```bash
bash ascendc-tests/probe-f204-aiv-ntt-keygen-device-44/run.sh -r cpu -v Ascend910B4
bash ascendc-tests/probe-f204-aiv-ntt-keygen-device-65/run.sh -r cpu -v Ascend910B4
```
