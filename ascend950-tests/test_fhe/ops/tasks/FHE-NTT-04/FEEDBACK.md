# FEEDBACK FHE-NTT-04

## 结果摘要
- outcome: PASS
- one_liner: start%4==2 的差乘了 stage 1 表第 1 号根，stage 1 蝶形用 0 号槽，GM 上仍是 [0,q)。N=65536 四条向量与 Host 相同。

## 2026-12-16 设备端点

主控已探活，本刀没有再探活。`ascend950-tests/test_fhe` 同步到 HiDevLab `/workspace/ascendc` 后，默认 `bash run.sh`：

```text
[wall_sec] 8.041
[kernel-run-timeout] wall_sec=8.041 budget=180s rc=0 bin=fhe_ntt_host
[PASS] all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
```

start%4==2 的差乘了 stage 1 表第 1 号根，stage 1 蝶形用 0 号槽，GM 上仍是 [0,q)。

和没有乘。根和 Shoup 从本次 `ColumnDit` 的 `wBase + 1*kFheColPairs + 1`、`wsBase` 的同样偏移读，正变换和逆变换各用自己的表。stage>=2 仍用 pair 下标。`PointwiseBlocks` 的 ω^{k2·j1} 没有改。

跑完 `npu-smi`：Ascend950PR Health OK，NPU Util 0%，`No running processes found in NPU 0`。没有残留进程要停。

N 与 q 没有改。行 DIT、点乘函数本体、扭转、转置、表和 Host 对照没有改。

## 对图谱的影响
| node_id | effect | evidence_path |
|---------|--------|---------------|
| D-EXP-ORDER | 阶段 3 的列方向 length=2 与 length=4 已融合；端点仍等于 Host | `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp`，远端 `bash run.sh` |
| F-LAZY-COL | 懒折叠仍在 ColButterflyVF。差先折进 [0,q) 再乘下一级根，写出 GM 的仍是 [0,q) | 同上 |

## 实际改动
- 只改 `ColumnDit` 的 stage 0 与 stage 1。另加 `BroadcastTwiddleVF`，把读到的标量根铺成 64 lane，供现有 `PointwiseVF` 使用。
- `ColButterflyVF`、`PointwiseVF`、行 DIT、`PointwiseBlocks` 的函数体没有改。

## 命令与关键日志
在仓库根：

```text
bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe
SYNC_PATHS_OK
bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && bash run.sh; echo RUN_SH_EXIT:$?'
RUN_SH_EXIT:0
[wall_sec] 8.041
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info | head -40'
NPU Util 0%，No running processes found in NPU 0
```

`RUN_SH_EXIT` 只是把 `bash run.sh` 的退出码打出来。跑的是默认 `bash run.sh`，预算 180s，没有加大。

## 意外发现
- 没有。端点一次通过。

## 建议下一刀
阶段 4：同一规则用于行方向。这一刀没有做。
