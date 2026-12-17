# TASK FHE-NTT-07

## 元数据
- task_id: FHE-NTT-07
- issued_at: 2026-12-17
- deadline_min: 40
- max_retries: 0
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-ckks-bootstrap-950.yaml
- related_nodes: [Q-EXPORT-QP, Q-EXPORT-EVALMOD, F-PAPER-COUNTS]
- hypothesis_under_test: 论文 PDF 与任务书已经写出可直接填进实现的 Q/P 表和 EvalMod 次数
- write_graph: no
- concurrency: solo
- implementer: 主控。本刀只核对文献，不写设备核，不上机。

## 目标（一句话）
列出 `Q-EXPORT-QP` 与 `Q-EXPORT-EVALMOD` 的来源和表格。列不出来就交 BLOCKED，不猜次数，不写核。

## 锁定参数
- \(N=65536\) 不变
- 阶段 1–5 的四条素数不变，不把它们称作论文链
- 素数条件仍是 \(2^{27}<q<2^{28}\) 且 \(2N\mid(q-1)\)
- 不采用 NiFHE 素数表，不把任务书的 55/60 bit 填进论文链

## 允许改动范围
- `ops/tasks/FHE-NTT-07/FEEDBACK.md`
- 禁止：改 `src/`、改 \(N\)、从 NiFHE 或 cann/crypto 抄素数、猜 Chebyshev 次数

## 步骤
1. 从 `library/documents/NPUFHE-Ascend-CKKS-2026.pdf` 抽出 Q/P 与 EvalMod 相关段落。
2. 对照 `library/documents/昇腾NPU-CKKS自举任务书-20261126.txt`。任务书写明固定系数必须从运行上下文导出。
3. 能填的格子写出来源章节。缺的列名原样列出。
4. 任一必填列没有出处，outcome 写 BLOCKED，停止。

## 验收
PASS 要有：每条 \(q\)、每条 \(p\) 的整数值和顺序，scale，各阶段塔数，自举 EvalMod 的系数、次数、倍角次数、pre/post/correction 和旋转索引。缺一列就是 BLOCKED。
