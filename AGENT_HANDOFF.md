# AGENT_HANDOFF

**日期**：2026-10-06  
**分支**：`main` @ `a96aa4bc`（已与 `origin/main` 同步）  
**机时**：**不用了**

## ★ 当前真相

- **cube-ntt incubating 三参数组全齐**（44 / 65 / 87 · KeyGen+Sign+Verify · CPU+SIM）
- CT 均 **Stop**；禁 stable / 禁 NPU 门禁
- **无现行 Write 刀**（待用户新命题：如 NPU / stable 晋级）
- push 阻塞已清除（用户 2026-10-06 授权后 `98a960ac..a96aa4bc` 已上远程）

## 87 证据

| 算子 | SIM tick |
|------|----------|
| KeyGen | **4797697** |
| Sign | **5019356** |
| Verify | accept **3547194** / reject **3485506** |

`/opt/cursor/artifacts/cube_*87_incubating_*.log`
