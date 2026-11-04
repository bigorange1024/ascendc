# FIPS 203 / ML-KEM — 优化方法

| 项 | 内容 |
|----|------|
| **跟踪** | [`qa/TODO.md`](../../qa/TODO.md) · **T-f203-opt-docs** |
| **正文（一文读完）** | **[`F203-ML-KEM-优化方法.pdf`](F203-ML-KEM-优化方法.pdf)** · 源 [`F203-ML-KEM-优化方法.tex`](F203-ML-KEM-优化方法.tex) |
| **编译** | `bash scripts/xelatex-clean.sh docs/notes/F203-ML-KEM-优化方法.tex` |
| **刷新** | 2026-11-04 |

> 优化叙事以 **TeX/PDF** 为准（完整流程 · 优化原理 · 硬件映射 · 性能口径与摘录表，不依赖跳转其它笔记）。  
> 本 Markdown 仅作入口；旧概况 [`ML-KEM-优化技术与性能瓶颈概况.md`](ML-KEM-优化技术与性能瓶颈概况.md) 为历史快照。

**摘要**：Ascend AI Core 上 ML-KEM（FIPS 203）Ops12 优化实现说明——计算流程、相对朴素路径的优化、AIC/AIV/UB/`RegTensor`/满核与 950 批处理映射；910B3 用 $\Sigma\mathrm{TD}$，950 用 $\mathrm{ops/s}$，禁止混表。F204/F205 另篇。
