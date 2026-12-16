# FEEDBACK FHE-NTT-03

## 结果摘要
- outcome: PASS
- one_liner: 列蝶形 VF 内未折叠的是 r 与写出前的 s、t，GM 上仍是 [0,q)；N=65536 四条向量与 Host 相同。

## 2026-12-16 设备端点

主控已探活，本刀没有再探活。`ascend950-tests/test_fhe` 同步到 HiDevLab `/workspace/ascendc` 后，默认 `bash run.sh`：

```text
[wall_sec] 8.002
[kernel-run-timeout] wall_sec=8.002 budget=180s rc=0 bin=fhe_ntt_host
[PASS] all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
```

未折叠的是 r 与写出前的 s、t，GM 上仍是 [0,q)。r 停在 [0, 137445095]，不减 q。s=u+r 上界 271793895。t=u+(2q-r)，2q=268697602。s 与 t 在 StoreAlign 前各两次「大于 q-1 则减 q」。只把折叠后的 s、t 写回 GM。

跑完 `npu-smi`：Ascend950PR Health OK，NPU Util 0%，`No running processes found in NPU 0`。没有残留进程要停。

N 与 q 没有改。行 DIT、点乘、扭转、转置、表和 Host 对照没有改。

## 对图谱的影响
| node_id | effect | evidence_path |
|---------|--------|---------------|
| Q-LAZY-VS-BIT | 列蝶形组内非规范剩余，写出前折回后端点仍等于 Host 数学 NTT | `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp` |
| D-HOLD-LAZY | 阶段 2 通过线在这一刀上成立：端点在 [0,q) 且与 Host 逐项相同 | 同上，远端 `bash run.sh` |
| D-EXP-ORDER | 阶段 2 的列蝶形已按「写出 UB 时恢复」跑通；阶段 3 尚未做 | 同上 |

## 实际改动
- 只改 `ColButterflyVF`。`ShoupMulReg`、`AddSubModReg`、行 DIT 标量路径都没改。
- 列蝶形不再调用这两个助手：`ShoupMulReg` 会把 r 折进 [0,q)，`AddSubModReg` 只减一次 q。点乘仍用 `ShoupMulReg`。
- 和 s 用 `sRaw`，原来的 u 用 `u0`，两个寄存器不共用。写出的是 `sOut` / `tOut`。

## 命令与关键日志
在仓库根：

```text
bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe
SYNC_PATHS_OK
bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && bash run.sh'
EXIT:0
[wall_sec] 8.002
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info | head -40'
NPU Util 0%，No running processes found in NPU 0
```

## 意外发现
- 按已证明的 r 上界，t 的下界是 131252507，可以小于 q。折叠仍是「大于 q-1 才减 q」，所以这种 t 不会被减。端点一次通过，没有改折叠次数。

## 建议下一刀
阶段 3：下一级根乘进这一组的广播常数。这一刀没有做。
