# F203 流程图清单

对应正文：`docs/notes/F203-ML-KEM-优化方法.tex`

| 嵌入文件名（无后缀） | 正文 `\label` | 说明 |
|----------------------|---------------|------|
| `fig-doc-split` | `fig:doc-split` | 910 / 950 文档结构 |
| `fig-910-aiv-e2e` | `fig:910-aiv-e2e` | 单核 AIV 全链解决方案概览 |
| `fig-910-o1-launch` | `fig:910-o1-launch` | O1 单 launch 全链（读图序落点） |
| `fig-910-o2-ntt` | `fig:910-o2-ntt` | O2 FwdNtt（与 alg:910-aiv-ntt 同名同序；`render_opt_flow.py`） |
| `fig-910-o3-ub` | `fig:910-o3-ub` | O3 UB 驻留内积（读图序落点） |
| `fig-910-o4-samplentt` | `fig:910-o4-samplentt` | O4 设备侧 SampleNTT |
| `fig-910-o5-compress` | `fig:910-o5-compress` | O5 同核 Compress |
| `fig-910-fullchip-flow` | `fig:910-fullchip-flow` | 满核一次 launch |
| `fig-910-cube-flow` | `fig:910-cube-flow` | Cube Tag5T |
| `fig-950-opt-map` | `fig:950-opt-map` | 950 Encaps 计算链 × O1–O9 |
| `fig-950-arch` | `fig:950-arch` | 950 Host 编排 + 多 AIV 分请求 |
| `fig-950-batch` | `fig:950-batch` | 950 independent_batch tiling |
| `fig-950-reg` | `fig:950-reg` | 950 RegTensor 热路径 |
| `fig-950-ntt` | `fig:950-ntt` | 950 寄存器蝶形 NTT |
| `fig-950-noise` | `fig:950-noise` | 950 噪声 AIV CBD + Cube Mmad |
| `fig-950-launch` | `fig:950-launch` | 950 按计算段拆 launch |

重画脚本：`python3 docs/notes/flowcharts/f203/render_opt_flow.py`（含 O1–O5 / e2e / 满核 / Cube）。

`draft-src/` 与 `fig-910-o2-solution-ops-v*` 为历史风格稿，可留档；正文嵌入以 `fig-910-o2-ntt`（脚本生成）为准。
