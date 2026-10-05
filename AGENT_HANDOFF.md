# AGENT_HANDOFF

**日期**：2026-10-05  
**分支**：`main`（本地 ahead 1：`52643946`；**push 因 GitHub token 失效失败**）  
**机时**：**不用了**

## ★ 当前真相

- **cube-ntt incubating 三参数组全齐**（44 / 65 / 87 · KeyGen+Sign+Verify · CPU+SIM）
- CT 均 **Stop**；禁 stable / 禁 NPU 门禁
- **无现行 Write 刀**（待用户新命题：如 NPU / stable 晋级）

## 阻塞

- `git push origin main` → `Invalid username or token`。请刷新凭据后推 `52643946`。

## 87 证据

| 算子 | SIM tick |
|------|----------|
| KeyGen | **4797697** |
| Sign | **5019356** |
| Verify | accept **3547194** / reject **3485506** |

`/opt/cursor/artifacts/cube_*87_incubating_*.log`
