# FEEDBACK FHE-NTT-10

## 结果摘要
- outcome: PASS
- one_liner: 行改成整掩码 Gather 后端点仍等于 Host；热态 NTT+INTT 的 launch 约 350 µs，约 7 s 的进程墙钟在启停。

## 2026-12-17 设备

q=134348801。不调用 Scatter。比较掩码只交给 Select。四条向量 PASS。

进程墙钟先是 7.616 s。随后在 Host 上把 launch 到 SynchronizeStream 的时间单独打印：

| 段 | 时间 |
|---|---|
| setup（aclInit 到表拷上设备） | 1.736 s |
| sync all_zero | 847.5 µs |
| sync one_half | 357.5 µs |
| sync one_q_minus_one | 350.0 µs |
| sync random | 349.1 µs |
| teardown（释放到 aclFinalize） | 4.360 s |
| main 合计 | 6.098 s |
| 进程墙钟 | 7.011 s |

一次 sync 含这条多项式的正变换和逆变换。后三次是热态，约 350 µs，小于论文 NTT 尾波的 1.13 ms。约 7 s 不是核的计算。

跑完 `npu-smi`：Ascend950PR，Health OK，Util 0%，无残留进程。

自举整段的 0.95 s 没有测。Q/P 和 EvalMod 仍没列出。
