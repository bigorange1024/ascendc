# TASK FHE-NTT-05

## 元数据
- task_id: FHE-NTT-05
- issued_at: 2026-12-16
- deadline_min: 40
- max_retries: 1
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [D-EXP-ORDER, F-FUSE-COL]
- hypothesis_under_test: 行方向六级蝶形在写回前用与列相同的两次折叠，端点仍等于 Host
- write_graph: no
- concurrency: solo
- implementer: 编码侧。主控不改核。

## 目标（一句话）
阶段 4：64 点行是另一方向，也是 16 级里的高段。每一级蝶形内部先留非规范差，写回这一级的槽位前折进 \([0,q)\)。四条向量仍与 Host 相同。

## 锁定参数
- \(N=65536\)，\(q=134348801\)，不改表，不改列 DIT，不改点乘
- 行继续用标量 Shoup。不要改回 Gather/Scatter。阶段 1 里那条向量路径在随机向量上整行出错
- 根的取法不变。本刀不把下一级行根乘进当前蝶形

## 必须实现的行蝶形
现在的 `MulMod` 在返回前已经减过 \(q\)。行的六级都改成下列标量，再写回 `kUbRow`：

1. \(r\) 是 Shoup 的低 32 位差，不减 \(q\)。已有证明：\(v,w\in[0,q)\) 时 \(r\in[0,137445095]\)，且小于 \(2q\)。
2. \(s=u+r\)。上界 271793895，小于 \(3q\)，不溢出 uint32。
3. \(t=u+(2q-r)\)，\(2q=268697602\)。不走会回绕的 \(u-r\)。
4. \(s\) 与 \(t\) 各做最多两次「大于等于 \(q\) 就减 \(q\)」。写回的值必须在 \([0,q)\)，下一级才能继续用这条 Shoup 证明。
5. 六级都做完之后，原来的 GM 写出不变。

低段 1024 点列已经在阶段 2、3 改过。本刀不要再改 `ColumnDit` 或 `ColButterflyVF`。

## 允许改动范围
- `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp` 里的行路径
- `ascend950-tests/test_fhe/ops/tasks/FHE-NTT-05/FEEDBACK.md`
- 禁止：改 \(N\) 或 \(q\)、改表、改列融合、Gather/Scatter、commit、push、开分支

## 步骤
1. 只改 `RowDit` 里那 32 对蝶形的乘加。中文注释写明界，以及为什么不用 Gather。
2. 仓库根执行。连不上一次即停：
   ```bash
   bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe
   bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && bash run.sh'
   bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info | head -40'
   ```
3. 默认 `bash run.sh`。退出码 124 写成 BLOCKED 后停止。
4. 端点不一致时只复查行的折叠次数，重跑一次。仍不一致则 FAIL，不要改列来迁就，不要改参数。

## 验收
四条向量 `[PASS]`，日志有 `[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同`。跑完 NPU 利用率 0，无残留进程。

## 反馈要求
`outcome` 取 PASS、FAIL 或 BLOCKED。PASS 要写墙钟，并写明：行的六级在写槽前折叠，GM 上仍是 \([0,q)\)，列融合没有改。
