# TASK FHE-NTT-04

## 元数据
- task_id: FHE-NTT-04
- issued_at: 2026-12-16
- deadline_min: 40
- max_retries: 1
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [D-EXP-ORDER, F-LAZY-COL]
- hypothesis_under_test: 列方向 length=2 的部分差支路先乘上下一级根，length=4 不再广播这颗根，端点仍等于 Host
- write_graph: no
- concurrency: solo
- implementer: 编码侧。主控不改核。

## 目标（一句话）
阶段 3：把列 DIT 下一级（length=4）的根乘进 length=2 这一组的差支路，length=4 的蝶形改为乘 1。四条向量仍与 Host 逐项相同。

## 锁定参数
- \(N=65536\)，\(q=134348801\)，不改表，不改 Host 对照
- 只动 `ColumnDit` 的 stage 0 与 stage 1。stage 2 及以后、行 DIT、点乘、扭转、转置、逆变换缩放都不改
- 正变换与逆变换都走 `ColumnDit`，根从各自的表里读，不要把整数根写死在核里
- 跨轴的 \(\omega^{k_2 j_1}\) 仍由 `PointwiseBlocks` 显式点乘

## 数学（本机已核对）
列长 1024。stage 0 的表根全是 1。stage 1 每个 4 点组里，j=0 的根是 1，j=1 的根是同一颗 \(w_{next}=\omega_{col}^{256}\)（逆变换换成逆根的同次幂）。

对 stage 0 的块起点 `start`：

- 先做现在的列蝶形（w 来自 stage 0 的表，实际是 1），保持 FHE-NTT-03 的懒折叠。写出 UB 的和、差已在 \([0,q)\)。
- 仅当 `start % 4 == 2` 时，把差再乘 \(w_{next}\)，乘完仍落在 \([0,q)\)，然后才写 GM。和不要乘。
- \(w_{next}\) 与它的 Shoup 商取 stage 1 表的第 1 号槽（0 号是 1，1 号是这颗根）。这一级每个 j=1 槽都是同一颗根，读第 1 号即可。

stage 1 的每一对都改用该级表的 0 号槽（w=1 与对应 Shoup），不要用 pair 下标去取 j=1 的旧根。后面的级仍用原来的 pair 下标。

本机用同一公式对 1024 点列、正根与逆根各比过逐级 DIT，结果相同。设备端点仍以 `bash run.sh` 为准。

## 允许改动范围
- `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp`
- `ascend950-tests/test_fhe/ops/tasks/FHE-NTT-04/FEEDBACK.md`
- 禁止：改 \(N\) 或 \(q\)、改 `gen_fhe_ntt_io.py`、改行 DIT、从 NiFHE 抄核、commit、push、开分支、手改 yaml

## 实现约束
- 差的额外乘法在写 GM 之前完成。不要把未乘 \(w_{next}\) 的 `start%4==2` 差写出 GM。
- 乘法的输入必须已在 \([0,q)\)。先用现有 `ColButterflyVF` 写出 UB，再用现有 `PointwiseVF` 乘差。不要把 Shoup 用到未折叠的 r 上。
- 寄存器若放不下，就拆成两次 VF，中间可以停在 UB，不要为此改蝶形数学。
- 复用已有 `DataCopy`、`PointwiseVF`、`ColButterflyVF`。不新调其它 AscendC API 时不必改查阅索引。
- 中文注释写明：哪一支乘了下一级根，为什么 stage 1 改读 0 号槽，为什么点乘 \(\omega^{k_2 j_1}\) 不动。

## 步骤
1. 按上面改 `ColumnDit`。正、逆两趟都会走到。
2. 仓库根执行，不要多轮探活。连不上一次即停：
   ```bash
   bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe
   bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && bash run.sh'
   bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info | head -40'
   ```
3. 默认 `bash run.sh`。退出码 124 当成挂死，写入 FEEDBACK 后停止。
4. 端点不一致时只复查「哪一支乘了根」和 stage 1 是否还在用旧的 j=1 根，重跑一次。仍不一致则 `outcome: FAIL`，不要改对照，不要改参数。

## 验收
四条向量 `[PASS]`，日志有 `[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同`。跑完 NPU 利用率 0，无残留进程。

## 反馈要求
`outcome` 取 PASS、FAIL 或 BLOCKED。PASS 要写墙钟，并写明：`start%4==2` 的差乘了 stage 1 表第 1 号根，stage 1 蝶形用 0 号槽，GM 上仍是 \([0,q)\)。
