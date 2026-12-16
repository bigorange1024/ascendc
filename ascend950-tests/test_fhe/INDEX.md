# test_fhe — CKKS / 自举子项目（ascend950-tests 内）

本目录是 **独立子项目**，不是 910 `examples/` 的 incubating，也 **不晋级** 到 `examples/stable/`。  
代码、文档、脚本和运行日志都放在这里；与同层 `probe-f203-*` / `probe-f204-*` / `probe-stable-ops-950` 的 PQC 批处理树分开。

## 目录（对齐仓库外层）

| 路径 | 对应外层 | 放什么 |
|------|----------|--------|
| `src/` | 根 `src/` | 实现（Host / 设备侧源码） |
| `include/` | 根 `include/` | 对外头文件 |
| `docs/` | 根 `docs/` | 本子项目文档。自举 **先读** [`docs/kb/`](docs/kb/INDEX.md) 与 [`docs/graphs/`](docs/graphs/INDEX.md) |
| `scripts/` | 根 `scripts/` | 本子项目构建、运行脚本。Host 对照：`scripts/host_math_ntt_intt.py` |
| `ops/tasks/` | — | 当刀 `TASK.md` 与 `FEEDBACK.md`。FHE-NTT-02 到 FHE-NTT-06 已在 950PR 通过；自举未开 |
| `logs/` | （运行产物） | 编译与运行日志；大文件不必提交 |

构建中间产物放 `build/`（已在本目录 `.gitignore`）。不要把产物写到 `ascend950-tests/` 根上。

## 材料（不在本目录内复制）

| 材料 | 位置 |
|------|------|
| 自举任务书 | `library/documents/昇腾NPU-CKKS自举任务书-20261126.txt` |
| NiFHE | `thirdparty/NiFHE-main/` |
| NPUFHE 论文 | `library/documents/NPUFHE-Ascend-CKKS-2026.pdf` |
| 可继承的 Skill / 知识库 | `qa/2026-12/2026-12-15-FHE-Skills与知识库梳理.md` |

CANN 仍按本层：旁路 **9.1**、真机 **950**。见上层 [`../INDEX.md`](../INDEX.md)。
