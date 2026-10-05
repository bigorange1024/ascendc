# AGENT_HANDOFF

**日期**：2026-10-05  
**分支**：`main`（**本地 ahead 1**：`cc145862` Sign/Verify；push 因 GitHub token 失效失败）  
**机时**：**不用了**

## ★ 当前真相

- **ML-DSA-44 cube-ntt incubating 三算子 CPU+SIM 齐**（CT → **Stop**）
  - KeyGen tick **1891996**（已 push `25926396`）
  - Sign **7472430** · Verify accept **2107661** / reject **2329200**（本地 `cc145862`，待重新 push）
- **下一参数组**：`T-MLDSA-CUBE-65-INCUBATING`（customspec 齐；写码已原则放行）
- 禁 stable / 禁 NPU 门禁

## 阻塞

- `git push`：`Invalid username or token`（`gh` 账户 token 失效）。需刷新凭据后再推 `cc145862`。

## 证据

- `examples/incubating/ml-dsa/ml-dsa-44/cube-ntt/*/STATUS.md`
- `/opt/cursor/artifacts/cube_*44_incubating_*.log`
