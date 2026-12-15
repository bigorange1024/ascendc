# AGENT_HANDOFF

**日期**：2026-12-15  
**分支 / tip**：`main`（FHE 子项目与自举推理图）  
**当日刀**：CKKS 自举资料收进 `ascend950-tests/test_fhe/`；自举实现图已 `rg_validate` 通过。

## ★ 下一刀

在 **950** 上讨论并实现 CKKS 自举：先读子项目知识库和推理图，再对照 NiFHE 与 NPUFHE 论文（复现，再谈加速）。

| 先读 | 路径 |
|------|------|
| 知识库 | `ascend950-tests/test_fhe/docs/kb/fhe-950-知识库.md` |
| 推理图 | `ascend950-tests/test_fhe/docs/graphs/rg-fhe-ckks-bootstrap-950.yaml`（可视化同名 `.viz.html`） |
| 代码 | `thirdparty/NiFHE-main/`（本机已解压，不进 Git） |
| 图谱工具 | `thirdparty/reasoning-graph-skill/`（本机已解压，不进 Git） |

开放问题：`Q-EXPORT-QP`、`Q-EXPORT-EVALMOD`、`Q-950-LATENCY`。

## ★ 不做

不把 PQC 的 `rg-*-950.yaml` 当自举图。不改 `.cursor/skills/`（未获当次确认）。不走 `examples/` 晋级。
