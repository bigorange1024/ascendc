# TASK FHE-NTT-10

## 元数据
- task_id: FHE-NTT-10
- issued_at: 2026-12-17
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [F-AIV28]
- hypothesis_under_test: 64 点行改成整掩码 Gather 之后，端点仍等于 Host，热态墙钟低于约 7.4 s
- write_graph: no

## 锁定
- N=65536，四条素数，28 个 AIV，列融合条件和两次折叠不变
- 不调用 Scatter。比较掩码只交给 Select

## 验收
先跑 q=134348801。端点失败或退出码 124 就停。端点通过再跑四条素数，记下墙钟。
