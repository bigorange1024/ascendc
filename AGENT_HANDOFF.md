# AGENT_HANDOFF

**日期**：2026-10-05  
**分支**：`main`（**禁分叉**；**禁自行 push** — 等用户授权）  
**机时**：**不用了**（NPU 真机待上线；incubating 验收仅 CPU/SIM）

## ★ 当前真相

- **Γ**：cube 批次 + Dep* 积木已 **certified**（用户确认 2026-10-05；见 `PENDING_CERT.md`）
- **Write CT**（按参数组拆 3 张 · `permit=GRANTED` · Write-prep）：
  - `T-MLDSA-CUBE-44-INCUBATING`
  - `T-MLDSA-CUBE-65-INCUBATING`
  - `T-MLDSA-CUBE-87-INCUBATING`
- **customspec**：9 份已落（一算子一份）· `examples/incubating/ml-dsa/ml-dsa-{44,65,87}/cube-ntt/exp-*-cube-ntt-*/`  
  **仅文档 · 无实现代码**
- 探针波 CT 仍 Stop；stable **不做**

## 下一刀

| 等你 | 暂缓 |
|------|------|
| 确认 customspec / 说「可以写代码」 | 未放行写 kernel |
| 授权后再 push | 自行 push / 分叉 |
| | NPU / stable |

## 证据

- `docs/specs/capability-graph/PENDING_CERT.md`（升 Γ 记录）
- 9× `*-实现方案-customspec.md`
