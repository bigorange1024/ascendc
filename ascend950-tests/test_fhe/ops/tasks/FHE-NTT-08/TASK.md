# TASK FHE-NTT-08

## 元数据
- task_id: FHE-NTT-08
- issued_at: 2026-12-17
- deadline_min: 40
- max_retries: 1
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [F-FOUR-PRIMES, Q-950-LATENCY]
- hypothesis_under_test: 同一套蝶形分到这块卡的 28 个 AIV 上，端点仍等于 Host，墙钟低于单 AIV 的约 7 s
- write_graph: no
- concurrency: solo
- implementer: 本会话。服务器已 CONNECT_OK，直接上机。

## 目标（一句话）
把已锁定的 NTT 按 28 个 AIV 切开。数学不变，只改谁做哪一块。

## 锁定参数
- \(N=65536\) 不变
- 素数仍是 134348801、135135233、136314881、138412033
- 列的 stage 0/1 融合条件不变，行的六级仍是标量
- 工人数用 2026-12-17 这块卡 `npu-smi` 的 Aicore Count = 28，不用论文的 40，也不用知识库里的 56/64
- 不做自举

## 允许改动范围
- `src/fhe_negacyclic_ntt.cpp`、`src/main.cpp`、`include/fhe_ntt_tables.hpp`
- `ops/tasks/FHE-NTT-08/FEEDBACK.md`
- 禁止：改 \(N\)、改折叠次数、改融合条件、从 NiFHE 抄核

## 步骤
1. `blockDim=kFheAivCount`。每个核都进入 `Run`，阶段之间 `SyncAll`。
2. 先只跑缺省的一条素数：
   ```bash
   bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe library/documents/CANN-AscendC算子开发接口参考-查阅索引.md
   bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && bash run.sh'
   ```
3. 四条向量都 PASS 之后，再跑四条素数。任一条端点失败或退出码 124 就停。

## 验收
端点与 Host 逐系数相同。记下墙钟。墙钟不低于单 AIV 约 7 s 时，结果仍可记 PASS（端点），但要写明性能没有下降。
