# AGENT_HANDOFF

**日期**：2026-10-05  
**分支**：`main`（本地 ahead：`52643946` + handoff + CT-87 subsequence 补齐；**push 因 GitHub token 失效**）  
**机时**：**不用了**

## ★ 当前真相

- **cube-ntt incubating 三参数组全齐**（44 / 65 / 87 · KeyGen+Sign+Verify · CPU+SIM）
- CT 均 **Stop**；`T-MLDSA-CUBE-87-INCUBATING` `stage_review`/`subsequence` 已与 44/65 同构对齐
- 禁 stable / 禁 NPU 门禁
- **无现行 Write 刀**（待用户新命题：如 NPU / stable 晋级）

## 阻塞

- `git push origin main` → `Invalid username or token`（`ASCENDC_GH_PAT` 401；Cursor managed `x-access-token` 亦失效）。
- 请刷新 GitHub 凭据后推本地 tip；可用 `/opt/cursor/artifacts/mldsa-cube-87-pending-push.bundle` 离线转交。

## 87 证据

| 算子 | SIM tick |
|------|----------|
| KeyGen | **4797697** |
| Sign | **5019356** |
| Verify | accept **3547194** / reject **3485506** |

`/opt/cursor/artifacts/cube_*87_incubating_*.log`
