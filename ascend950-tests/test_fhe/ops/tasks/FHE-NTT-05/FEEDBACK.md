# FEEDBACK FHE-NTT-05

## 结果摘要
- outcome: PASS
- one_liner: 行的六级在写槽前折叠，GM 上仍是 [0,q)，列融合没有改。N=65536 四条向量与 Host 相同。

## 2026-12-16 设备端点

主控已探活，本刀同步时再探活一次，`CONNECT_OK`。`ascend950-tests/test_fhe` 同步到 HiDevLab `/workspace/ascendc` 后，默认 `bash run.sh`：

```text
[wall_sec] 8.205
[kernel-run-timeout] wall_sec=8.205 budget=180s rc=0 bin=fhe_ntt_host
[PASS] all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
```

行的六级在写槽前折叠，GM 上仍是 [0,q)，列融合没有改。

r 是 Shoup 低 32 位差，不减 q。v 和 w 已在 [0,q) 时 r 在 [0,137445095]，小于 2q。s=u+r，上界 271793895，小于 3q。t=u+(2*134348801-r)，2q=268697602，不走会回绕的 u-r。s 和 t 各自最多减两次 q，>=q 才减。写回 kUbRow 的值在 [0,q)。六级之后原来的 GM 写出没有改。根仍按本级 pair 下标取。不用 Gather/Scatter。

跑完 `npu-smi`：Ascend950PR Health OK，NPU Util 0%，`No running processes found in NPU 0`。没有残留进程要停。

N 与 q 没有改。ColumnDit、ColButterflyVF、PointwiseVF、表没有改。

## 对图谱的影响
| node_id | effect | evidence_path |
|---------|--------|---------------|
| D-EXP-ORDER | 阶段 4 的行方向六级在写回槽位前做与列相同的两次折叠；端点仍等于 Host | `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp`，远端 `bash run.sh` |
| F-FUSE-COL | 列方向 stage0/stage1 融合这一刀没有改 | 同上，ColumnDit 与 ColButterflyVF 未改 |

## 实际改动
- 只改 `RowDit` 里 32 对蝶形的乘加。另加仅供行使用的标量助手 `RowPairFold`。
- 行路径不再调用会在返回前减 q 的 `MulMod`。
- `ColumnDit`、`ColButterflyVF`、`PointwiseVF`、表、N、q 没有改。

## 命令与关键日志
在仓库根：

```text
bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe
SYNC_PATHS_OK
bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && bash run.sh; echo RUN_SH_EXIT:$?'
RUN_SH_EXIT:0
[wall_sec] 8.205
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info | head -40'
NPU Util 0%，No running processes found in NPU 0
```

`RUN_SH_EXIT` 只是把 `bash run.sh` 的退出码打出来，避免连接脚本把非零退出当成断线重跑。跑的是默认 `bash run.sh`，预算 180s，没有加大。端点一次通过，没有重跑。

## 意外发现
- 没有。端点一次通过。

## 建议下一刀
行的六级已在写槽前折进 [0,q)。这一刀没有改列融合，也没有把下一级行根乘进当前蝶形。
