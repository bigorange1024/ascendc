# TASK FHE-NTT-09

## 元数据
- task_id: FHE-NTT-09
- issued_at: 2026-12-17
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [F-AIV28]
- hypothesis_under_test: 列组留在 UB、行表只搬一次之后，端点仍等于 Host，热态墙钟低于约 7.4 s
- write_graph: no

## 锁定
- N=65536，四条素数，28 个 AIV，列融合条件和行的标量六级不变
- length=1024 的列级仍按对搬，因为 256 KiB 放不进 192 KiB 缓冲

## 验收
先跑 q=134348801。端点失败或退出码 124 就停。端点通过再跑四条素数，记下墙钟。
