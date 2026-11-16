# F203 流程图清单

对应正文：`docs/notes/F203-ML-KEM-优化方法.tex`

| 嵌入文件名（无后缀） | 正文 `\label` | 说明 |
|----------------------|---------------|------|
| `fig-doc-split` | `fig:doc-split` | 910 / 950 文档结构 |
| `fig-910-aiv-e2e` | `fig:910-aiv-e2e` | 单核 AIV 全链解决方案概览 |
| `fig-910-o1-launch` | `fig:910-o1-launch` | O1 单 launch 全链（读图序落点） |
| `fig-910-o2-ntt` | `fig:910-o2-ntt` | O2 FwdNtt（读图序落点） |
| `fig-910-o3-ub` | `fig:910-o3-ub` | O3 UB 驻留内积（读图序落点） |
| `fig-910-o4-samplentt` | `fig:910-o4-samplentt` | O4 设备侧 SampleNTT |
| `fig-910-o5-compress` | `fig:910-o5-compress` | O5 同核 Compress |
| `fig-910-fullchip-flow` | `fig:910-fullchip-flow` | 满核一次 launch |
| `fig-910-cube-flow` | `fig:910-cube-flow` | Cube Tag5T |
| `fig-950-arch` | `fig:950-arch` | 950 调用链（暂未按新体例重画） |
| `fig-950-batch` | `fig:950-batch` | 950 分请求 |
| `fig-950-reg` | `fig:950-reg` | 950 寄存器热路径 |

重画脚本：`python3 docs/notes/flowcharts/f203/render_opt_flow.py`（不含 O2；O2 见 v5.4 大字版）。

当前目录下的 PDF/PNG 仅为占位草稿；正式图定画法后再替换。
`draft-src/` 里是 Graphviz `.dot`，可删可留，**不是**终稿要求。

## 风格确认稿（O2，讨论中 · 先不嵌 TeX）

| 文件 | 含义 |
|------|------|
| `fig-910-o2-solution-ops-v5_3-opt-marks-reading-order` | **现行**：①②③ 按读图先后 |
| `fig-910-o2-solution-ops-v5_2-opt-marks` / `v5-flow-only` | 已同步为 v5.3 内容 |
| `fig-910-o2-solution-ops-v4-components` | 试套 GM/MTE/UB/Vector（后续泳道参考） |
| `fig-910-o2-solution-ops-v3` | 纯操作序列初稿 |

计划：确认落点标注 → 再画「泳道 + 流程」完整图。

**已嵌入正文**：`fig-910-o2-ntt` ← v5.3；O2 手段/图注/算法注释用 `(1)(2)(3)` 与图角标一致（读图序）。
