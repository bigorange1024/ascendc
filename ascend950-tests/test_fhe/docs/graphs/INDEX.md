# test_fhe 知识图谱

做自举实现时先读本目录的图，再读 [`../kb/fhe-950-知识库.md`](../kb/fhe-950-知识库.md)。

| 文件 | 内容 |
|------|------|
| [rg-fhe-ckks-bootstrap-950.yaml](rg-fhe-ckks-bootstrap-950.yaml) | **自举实现专用**推理图（41 节点：4 问、25 事实、7 推理、5 决策） |
| [rg-fhe-paper-repro-950.yaml](rg-fhe-paper-repro-950.yaml) | **复现实验**推理图（29 节点：4 问、16 事实、5 推理、4 决策） |

重跑生成器（不要手改 yaml）：

```bash
python3 ascend950-tests/test_fhe/scripts/gen_bootstrap_rg.py
python3 ascend950-tests/test_fhe/scripts/gen_repro_rg.py
```

图里已经回答的是实现次序（`D-IMPL-ORDER`）。仍开放、会堵住后段的问题：

- `Q-EXPORT-QP`：FHE-NTT-07 后仍缺素数整数、scale 和各阶段塔数。论文有两套计数，见 `F-PAPER-COUNTS`。不从 GPU 导出（`D-950-ONLY`）
- `Q-EXPORT-EVALMOD`：自举 Chebyshev 系数与倍角次数尚未导出。ResNet 的 59 次不是这一项
- `Q-950-LATENCY`：950 热态时延尚未测量

2026-12-15 补入论文三件优化（`F-BO-NTT`、`F-COMPACT-SHOUP`、`F-CAPT`）和 950 热路径决定：用 RegTensor 改写 BO-NTT（`J-REGTENSOR-RECAST`），不把 910B4 的 Cube 矩阵 NTT 当主路径。`F-REGTENSOR-CONTRACT` 来自 cannbot-knowledge 的 950 卡：VL 256 字节、最多 32 个寄存器、寿命只在单个 VF 内。`F-CRYPTO-NTT-NOT-BASE`：cann/crypto 的 NTT 只作参考，单相核不超过 256，不扩成 950 的 65536 点实现。`F-MATH-ORACLE` 在本自举图：\(N=65536\)、\(q=134348801\) 的 Host 对照已核对四条向量往返，正变换端点在 \([0,q)\)。阶段计划见 [`../plans/950-自举阶段性计划.md`](../plans/950-自举阶段性计划.md)。

复现实验图回答的是前五段怎么做（`D-EXP-ORDER`）。通过线是数学 NTT 的端点规范剩余。NiFHE 不作为评价标准。`F-THREE-NUMS` 只补一句：单素数已锁定，Host 对照记在自举图 `F-MATH-ORACLE`，本图不另立同名节点。`Q-LAZY-VS-BIT` 已由 FHE-NTT-03 回答。FHE-NTT-04 到 FHE-NTT-06 记在 `F-FUSE-COL`、`F-LAZY-ROW`、`F-FOUR-PRIMES`：列根合并、行折叠、四个 28 bit 素数都在 950PR 上对齐 Host。仍开放的是论文 Q/P（`Q-EXPORT-QP`，FHE-NTT-07 确认 PDF 没有素数表）。`F-SYNC-US` 记下单条多项式 NTT+INTT 热态约 350 µs；`Q-950-LATENCY` 里自举整段的 0.95 s 还没测。未列 Q/P 之前不开自举。实验步骤见 [`../plans/950-自举实验计划.md`](../plans/950-自举实验计划.md)。可视化见 [rg-fhe-paper-repro-950.viz.html](rg-fhe-paper-repro-950.viz.html)。yaml 以生成器为准；这页可视化还是 2026-12-15 的布局。

`docs/specs/reasoning-graphs/rg-*-950.yaml` 是 PQC 算子图，不在本目录。两张图都已用 `thirdparty/reasoning-graph-skill` 的 `rg_validate.py` 通过。自举实现图的可视化见 [rg-fhe-ckks-bootstrap-950.viz.html](rg-fhe-ckks-bootstrap-950.viz.html)。
