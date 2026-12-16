# FEEDBACK FHE-NTT-06

## 结果摘要
- outcome: PASS
- one_liner: 同一套蝶形换 2 个、再换 4 个 28 bit 素数，四条向量的端点都等于各自的 Host NTT。
- 两素数墙钟: 14.646s
- 四素数墙钟: 29.027s

## 2026-12-16 设备端点

主控已探活。本刀 `sync_paths` 再探活一次，`CONNECT_OK`。`ascend950-tests/test_fhe` 同步到 HiDevLab `/workspace/ascendc` 后，先跑两条，两条都过再跑四条。

两素数 `FHE_PRIMES="134348801 135135233"`：

```text
[prime_wall_sec] q=134348801 wall_sec=7.231
[PASS] q=134348801 all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=134348801 one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=134348801 one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=134348801 random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[prime_wall_sec] q=135135233 wall_sec=7.415
[PASS] q=135135233 all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=135135233 one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=135135233 one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=135135233 random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[round_wall_sec] 14.646
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
RUN_SH_EXIT:0
```

四素数 `FHE_PRIMES="134348801 135135233 136314881 138412033"`：

```text
[prime_wall_sec] q=134348801 wall_sec=7.011
[PASS] q=134348801 all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=134348801 one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=134348801 one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=134348801 random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[prime_wall_sec] q=135135233 wall_sec=7.214
[PASS] q=135135233 all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=135135233 one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=135135233 one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=135135233 random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[prime_wall_sec] q=136314881 wall_sec=7.410
[PASS] q=136314881 all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=136314881 one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=136314881 one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=136314881 random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[prime_wall_sec] q=138412033 wall_sec=7.392
[PASS] q=138412033 all_zero 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=138412033 one_half 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=138412033 one_q_minus_one 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[PASS] q=138412033 random 正变换=[0,q) 与 Host 相同 逆变换回到原系数
[round_wall_sec] 29.027
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
RUN_SH_EXIT:0
```

134348801 的四条向量在两轮里都是 `[PASS]`，没有退步。每个素数的正变换落在自己的 `[0,q)`，逆变换回到该素数下的原系数。

墙钟是各素数 `kernel-run-timeout` 的 `[wall_sec]` 之和，不含编译和生成表。两素数 7.231+7.415=14.646。四素数 7.011+7.214+7.410+7.392=29.027。

列融合条件仍是 `start%4==2`，stage 1 仍读 0 号槽。行仍是最多两次折叠。没有第三次，没有 Gather，N 没有改，没有写自举。

跑完 `npu-smi`：Ascend950PR Health OK，NPU Util 0%，`No running processes found in NPU 0`。没有残留进程要停。

## 对图谱的影响
| node_id | effect | evidence_path |
|---------|--------|---------------|
| D-EXP-ORDER | 阶段 5 把模数改成 launch 参数。2 个、再 4 个 28 bit 素数的端点仍等于各自的 Host NTT | `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp`，远端两轮 `bash run.sh` |
| F-LAZY-ROW | 行的六级仍是写槽前最多两次折叠，没有加第三次 | 同上，`RowPairFold` |

`write_graph: no`，没有改 yaml。

## 实际改动
- 核参数增加 `uint32_t q`。Host launch 传入。加减、`2*q` 和 `q-1` 比较都用这个 q，不再读 `kFheQ` / `kFheQm1`。
- `kFheQm1` 的立即数比较改成与寄存器中的 `q-1` 做 `Compare`。点乘仍只减一次 q。列和行仍最多减两次。
- `kFheQ` 留在头文件里，只作第一条素数的缺省常数。表偏移不变，表值按当前 q 重算。
- `host_math_ntt_intt.py` 的 `Q` 读 `FHE_Q`，缺省 134348801。单位根仍从底数 2 往上找第一个，NTT 函数没有另写。
- `run.sh` 按 `FHE_PRIMES` 顺序跑，一个失败就停。每个素数的 input、golden、output 在各自的 q 子目录。

## 命令与关键日志
在仓库根：

```text
bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe
SYNC_PATHS_OK
bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && FHE_PRIMES="134348801 135135233" bash run.sh; echo RUN_SH_EXIT:$?'
RUN_SH_EXIT:0
[round_wall_sec] 14.646
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && FHE_PRIMES="134348801 135135233 136314881 138412033" bash run.sh; echo RUN_SH_EXIT:$?'
RUN_SH_EXIT:0
[round_wall_sec] 29.027
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info'
NPU Util 0%，No running processes found in NPU 0
```

`RUN_SH_EXIT` 只是把 `bash run.sh` 的退出码打出来，避免连接脚本把非零退出当成断线重跑。两条都过之后才跑四条。没有失败后改蝶形，也没有加任务书以外的素数。

## 意外发现
- 没有端点失败。138412033 的单位根底数是现有搜索找到的 5，前三个素数的底数是 3。搜索函数没有改。

## 建议下一刀
阶段 5 的 4 个素数都已通过。自举链仍不开。
