# test_fhe 知识图谱

做自举实现时先读本目录的图，再读 [`../kb/fhe-950-知识库.md`](../kb/fhe-950-知识库.md)。

| 文件 | 内容 |
|------|------|
| [rg-fhe-ckks-bootstrap-950.yaml](rg-fhe-ckks-bootstrap-950.yaml) | **自举实现专用**推理图（30 节点，Q→F→J→D） |

重跑生成器（不要手改 yaml）：

```bash
python3 ascend950-tests/test_fhe/scripts/gen_bootstrap_rg.py
```

图里已经回答的是实现次序（`D-IMPL-ORDER`）。仍开放、会堵住后段的问题：

- `Q-EXPORT-QP`：完整 Q/P 与塔数尚未从运行上下文导出
- `Q-EXPORT-EVALMOD`：Chebyshev 系数与倍角次数尚未导出
- `Q-950-LATENCY`：950 热态时延尚未测量

`docs/specs/reasoning-graphs/rg-*-950.yaml` 是 PQC 算子图，不在本目录。本图已用 `thirdparty/reasoning-graph-skill` 的 `rg_validate.py` 通过，可视化见 [rg-fhe-ckks-bootstrap-950.viz.html](rg-fhe-ckks-bootstrap-950.viz.html)。
