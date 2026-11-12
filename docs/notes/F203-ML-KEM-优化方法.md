# FIPS 203 / ML-KEM — 优化实现

| 项 | 内容 |
|----|------|
| **跟踪** | [`qa/TODO.md`](../../qa/TODO.md) · **T-f203-opt-docs** |
| **正文** | **[`F203-ML-KEM-优化方法.pdf`](F203-ML-KEM-优化方法.pdf)** · [`F203-ML-KEM-优化方法.tex`](F203-ML-KEM-优化方法.tex) |
| **写法** | [`技术总结写作模板.md`](技术总结写作模板.md)；中文母语学术表达 |
| **910 顺序** | **先单核 AIV** → 满核多实例 → Cube 对照 |
| **编译** | `bash scripts/xelatex-clean.sh docs/notes/F203-ML-KEM-优化方法.tex` |
| **刷新** | 2026-11-12（先写优化点 O1–O5 + 设计/数据流图，算法框后置；Gather NTT 为 AscendC 向量路径） |

本 Markdown 仅入口。950 章保留；图示可后刷。
