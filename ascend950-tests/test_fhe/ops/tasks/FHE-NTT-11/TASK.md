# TASK FHE-NTT-11

## 元数据
- task_id: FHE-NTT-11
- issued_at: 2026-12-17
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [F-SYNC-US, Q-950-LATENCY]
- hypothesis_under_test: 只做正变换时，热态 sync 仍小于 1.13 ms，且正变换端点等于 Host
- write_graph: no

## 锁定
- N=65536，q 缺省 134348801，28 个 AIV
- 蝶形、列融合、两次折叠、表布局不改
- 默认 `bash run.sh` 仍是 NTT+INTT，四条向量都对拍

## 非默认
`FHE_FWD_ONLY=1` 时，全体 AIV 在正变换写出后的同一点返回，不进入逆变换，也不再碰到逆变换里的 SyncAll。Host 只对拍正变换，打印热态 sync_us。这是调试路径，不写进默认命令。

## 验收
1. `bash run.sh`：四条向量的正变换和逆变换都等于 Host。
2. `FHE_FWD_ONLY=1 bash run.sh`：正变换等于 Host。记下第一次和随后三次的 sync_us。
3. 端点失败或退出码 124 就停，不改 N 或 q。

## 还不做
不跑四个素数的同一次 launch（那是 FHE-NTT-12）。不写 Compact Shoup、rescale、EvalMod 或完整自举。
